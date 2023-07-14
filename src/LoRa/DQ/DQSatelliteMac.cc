//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

#include "DQSatelliteMac.h"

#include <cmath>
#include <string.h>
#include <iostream>
#include <fstream>
#include <cstring>
#include <sstream>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

#include "inet/common/ModuleAccess.h"
#include "inet/common/ProtocolTag_m.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "LoRaPhy/LoRaPhyPreamble_m.h"
#include "LoRaApp/SimpleLoRaApp.h"


namespace flora {

Define_Module(DQSatelliteMac);

DQSatelliteMac::~DQSatelliteMac() {
    cancelAndDelete(eventListenARSStart);
    cancelAndDelete(eventListenARSEnd);
    cancelAndDelete(eventARSSuccess);
    cancelAndDelete(eventARSCollision);
    cancelAndDelete(eventListenDataStart);
    cancelAndDelete(eventListenDataEnd);
    cancelAndDelete(eventBroadcastFBP);
}

void DQSatelliteMac::initialize(int stage) {
    MacProtocolBase::initialize(stage);
    if (stage == INITSTAGE_LOCAL) {
        outGate = findGate("upperMgmtOut");

        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        getSimulation()->getSystemModule()->subscribe("LoRaGWRadioReceptionFinishedCorrect", this);
        getSimulation()->getSystemModule()->subscribe("LoRaGWRadioReceptionFinishedIgnoring", this);
        radio = check_and_cast<inet::physicallayer::IRadio *>(radioModule);

        const char *addressString = par("address");
        if (!strcmp(addressString, "auto")) {
            // assign automatic address
            address = MacAddress::generateAutoAddress();
            // change module parameter from "auto" to concrete address
            par("address").setStringValue(address.str().c_str());
        }
        else {
            address.setAddress(addressString);
        }

        this->propDelayARS = this->computePropagationDelay(par("arsPacketLengthBits"), par("LoRaSF"));
        this->propDelayData = this->computePropagationDelay(par("dataPacketLengthBits"), par("LoRaSF"));
        this->propDelayFBP = this->computePropagationDelay(par("fbpPacketLengthBits"), par("LoRaSF"));

        this->state = LISTENING_ARS;
        scheduleAt(simTime(), this->eventListenARSStart);
    }
    else if (stage == INITSTAGE_LINK_LAYER) {
        radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_TRANSCEIVER);
    }
}

void DQSatelliteMac::finish() {
    recordScalar("numFBPPacketsSent", numFBPPacketsSent);

    recordScalar("numDataPacketsReceived", numDataPacketsReceived);
    for (auto const& entry : this->numDataPacketsReceivedByNodeId) {
        std::string label = std::string("numDataPacketsReceivedByNodeId[") + entry.first + std::string("]");
        recordScalar(label.c_str(), entry.second);
    }
}

void DQSatelliteMac::configureNetworkInterface() {
    MacAddress address = parseMacAddressParameter(par("address"));

    // generate a link-layer address to be used as interface token for IPv6
    networkInterface->setMacAddress(address);

    // capabilities
    networkInterface->setMtu(par("mtu"));
    networkInterface->setMulticast(true);
    networkInterface->setBroadcast(true);
    networkInterface->setPointToPoint(false);
}

void DQSatelliteMac::handleSelfMessage(cMessage *msg) {
    switch (this->state) {
        case LISTENING_ARS: {
            if (msg == this->eventListenARSStart) {
                radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_RECEIVER);

                // Record the current start time for this round of ARS messages, this will be used
                // to compute the elapsed time so we can figure out which contention slot a message
                // was sent in
                this->listenARSStartTime = simTime();

                double listenARSEndTime = par("numContentionSlots").intValue() * (propDelayARS + par("arsPropDelayGuard").doubleValue());
                scheduleAt(simTime() + listenARSEndTime, this->eventListenARSEnd);

                // Instantiate FBP
                auto frame = makeShared<DQFrame>();
                frame->setKind(DQ_FBP);
                frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
                frame->setTransmitterAddress(this->getAddress());
                frame->setLoRaSF(par("LoRaSF"));
                frame->setLoRaTP(par("LoRaTP"));
                frame->setLoRaCR(par("LoRaCR"));
                frame->setLoRaBW(inet::units::values::Hz(par("LoRaBW")));
                frame->setLoRaCF(inet::units::values::Hz(par("LoRaCF")));
                frame->setChunkLength(B(par("headerLength").intValue()));

                this->currentFBP = frame;
            } else if (msg == this->eventListenARSEnd) {
                // TODO testing
                for (int i = 0; i < this->currentFBP->getContentionSlotsArraySize(); i++) {
                    EV << "Slot " << i << ": " << this->currentFBP->getContentionSlots(i) << endl;
                }

                // If there are any nodes in the data transmission queue we will listen to the next one, otherwise we can
                // skip that part of the frame and immediately broadcast the feedback packet
                if (this->dtqLen > 0) {
                    this->state = LISTENING_DATA;

                    scheduleAt(simTime(), this->eventListenDataStart);

                    double listenDataEndTime = this->propDelayData + par("dataPropDelayGuard").doubleValue();
                    scheduleAt(simTime() + listenDataEndTime, this->eventListenDataEnd);
                } else {
                    this->state = BROADCASTING_FBP;

                    scheduleAt(simTime() + par("ifsGuard").doubleValue(), this->eventBroadcastFBP);
                }
            } else if (msg == this->eventARSSuccess || msg == this->eventARSCollision) {
                // Compute current contention slot by converting elapsed time to slot index
                double slotDuration = propDelayARS + par("arsPropDelayGuard").doubleValue();
                double relativeElapsedTime = simTime().dbl() - this->listenARSStartTime.dbl();
                int slot = std::floor(relativeElapsedTime / slotDuration);

                // Compute contention slot kind from event
                SlotKind slotKind;
                if (msg == this->eventARSSuccess) slotKind = DQ_SUCCESS;
                if (msg == this->eventARSCollision) slotKind = DQ_COLLISION;

                // Update feedback packet
                this->currentFBP->setContentionSlots(slot, slotKind);
            } else {
                // We assume any other message send in this state is a packet from the node
                // TODO might as well delete this earlier, unless its used for analytics
                delete msg;
            }

            break;
        }
        case LISTENING_DATA: {
            if (msg == this->eventListenDataStart) {
                radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_RECEIVER);
            } else if (msg == this->eventListenDataEnd) {
                this->state = BROADCASTING_FBP;

                scheduleAt(simTime() + par("ifsGuard").doubleValue(), this->eventBroadcastFBP);
            } else {
                // This will be a data packet coming from a node during the collision-free data slot
                if (hasGUI()) getParentModule()->getParentModule()->bubble("RECEIVED DATA FRAME");
                this->numDataPacketsReceived++;

                auto pkt = check_and_cast<Packet *>(msg);
                const auto &frame = pkt->peekAtFront<DQFrame>();
                this->numDataPacketsReceivedByNodeId[frame->getTransmitterAddress().str()]++;

                delete msg;
            }

            break;
        }
        case BROADCASTING_FBP: {
            if (msg == this->eventBroadcastFBP) {
                radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_TRANSMITTER);

                // Broadcast FBP packet from memory
                auto packet = new Packet("FBP");

                auto reqTag = packet->addTagIfAbsent<MacAddressReq>();
                reqTag->setDestAddress(MacAddress::BROADCAST_ADDRESS);
                reqTag->setSrcAddress(this->getAddress());

                auto protocolTag = packet->addTagIfAbsent<PacketProtocolTag>();
                protocolTag->setProtocol(&Protocol::apskPhy);

                packet->insertAtFront(this->currentFBP);

                sendDown(packet);

                this->numFBPPacketsSent++;
                if (hasGUI())
                    getParentModule()->getParentModule()->bubble("SENT FBP");

                // Decrement DTQ and CRQ lengths
                this->dtqLen = std::max(this->dtqLen - 1, 0);
                this->crqLen = std::max(this->crqLen - 1, 0);

                // Compute new DTQ length
                int numSuccessSlots = 0;
                for (int i = 0; i < this->currentFBP->getContentionSlotsArraySize(); i++) {
                    if (this->currentFBP->getContentionSlots(i) == DQ_SUCCESS) {
                        numSuccessSlots++;
                    }
                }
                this->dtqLen += numSuccessSlots;

                // Compute new CRQ length
                int numCollisionSlots = 0;
                for (int i = 0; i < this->currentFBP->getContentionSlotsArraySize(); i++) {
                    if (this->currentFBP->getContentionSlots(i) == DQ_COLLISION) {
                        numCollisionSlots++;
                    }
                }
                this->crqLen += numCollisionSlots;

                this->state = LISTENING_ARS;

                double listenARSStartTime = this->propDelayFBP + par("fbpPropDelayGuard").doubleValue();
                scheduleAt(simTime() + listenARSStartTime, this->eventListenARSStart);
            }

            break;
        }
    }
}

void DQSatelliteMac::handleUpperMessage(cMessage *msg) {}

void DQSatelliteMac::handleLowerMessage(cMessage *msg) {
    auto pkt = check_and_cast<Packet *>(msg);
    pkt->popAtFront<LoRaPhyPreamble>();
    const auto &frame = pkt->peekAtFront<DQFrame>();

    if (frame->getKind() == DQ_ARS || frame->getKind() == DQ_DATA) {
        EV << this->state << endl;
        scheduleAt(simTime(), msg);
    } else {
        delete msg;
    }
}

void DQSatelliteMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) {
    Enter_Method_Silent();

    double listenARSEndTime = par("numContentionSlots").intValue() * (propDelayARS + par("arsPropDelayGuard").doubleValue());
    bool isContentionSlot = simTime() < this->listenARSStartTime + listenARSEndTime;
    if (isContentionSlot) {
        const char *signalName = getSignalName(signalID);
        if (strcmp(signalName, "LoRaGWRadioReceptionFinishedCorrect") ==0 && (int)value == par("satIndex").intValue()) {
            scheduleAt(simTime(), this->eventARSSuccess);
        } else if (strcmp(signalName, "LoRaGWRadioReceptionFinishedIgnoring") ==0 && (int)value == par("satIndex").intValue()) {
            scheduleAt(simTime(), this->eventARSCollision);
        }
    }
}

double DQSatelliteMac::computePropagationDelay(int packetLenBits, int SF) {
    double PL = (double) packetLenBits / 8;       // Packect Length of PHYpayload [bytes]  //64;//uniform(24, 65);
    int num_channelOrthogonal = SF - 7;  // Orthogonal channel representing SF

    const int BW = 125e3;               // Bandwith of operation [Hz]
    const double CR = 1;                // Coding Rate ( CodingRate = 4/5 )

    const int n_preamble = 8;           // Programmed preamble length ( n_preamble = 8 symbols por default para EU y US en [3] )
    const bool IH = 0;                  // IH = 1 when Implicit Header mode is enabled, and IH = 0( uplink[3,1], downlink[3] ) when Explicit Header mode is used [2].
    const bool CRC = 1;                 // CRC indicates the presence of the payload, CRC = 1( uplink[3,1]) when ON and CRC = 0 ( downlink[3] ) when OFF.
    const int SW = 8;                   // SW is the length of synchronization word ( SW = 8 bits por default para EU y US en [3,1] ).

    bool DE = 0;                     // DE set to 1 indicates the use of the low data rate optimization, 0 when disabled
    if( BW == 125e3 )                // Low Data Rate Optimization [5,6]
    {
       if( SF == 11 or SF == 12)
       {
          DE = 1;
       }
    }
    else if( BW == 250e3 and SF == 12)
    {
       DE = 1;
    }


    // ******  Computed values [2] ******

    double T_sym = pow(2,SF) / BW;    // Symbol time

    double CodingRate = 4 /(CR + 4);  // Coding Rate

    double N = 8*PL - 4*SF + 28 + 16*CRC - 20*IH;   // N = (-4*SF + 28 - 20*IH) + 8*PL + 16*CRC = NO_se_sabe + bits_PHYPayload + bits_PayloadCRC
    double D = 4*(SF - 2*DE);
    double value_cmp_1 = ceil( N/D )*(CR + 4);      // N/D -> Conversión de bits a símbolos porque se divide entre SF con DE = 0. // Multiplicar por (nCR + 4) -> Codificación de los symbolos del payload conformado por los bits_PHYPayload + bits_CRC
    double value_cmp_2 = 0;
    double numSymbols_Header_codedPHYPayload_codedPayloadCRC = 8 + std::max(value_cmp_1, value_cmp_2); // Number of symbols from coded payload plus 8 symbols from Header
    double numSymbols_Preamble = (n_preamble + 4.25);                                             // El "n_preamble" para LoRa es el número de símbolos que representa el preambulo.

    double T_Header_codedPHYPayload_codedPayloadCRC = numSymbols_Header_codedPHYPayload_codedPayloadCRC * T_sym;
    double T_Preamble = numSymbols_Preamble * T_sym;                                              // Preamble duration

    return T_Preamble + T_Header_codedPHYPayload_codedPayloadCRC;                                  // Time on air of frame LoRa for current transmission [seg]
}


MacAddress DQSatelliteMac::getAddress() {
    return address;
}

}
