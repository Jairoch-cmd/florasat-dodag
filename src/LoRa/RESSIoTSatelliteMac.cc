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

#include "RESSIoTSatelliteMac.h"

#include <cmath>
#include <string.h>
#include <iostream>
#include <fstream>
#include <cstring>
#include <sstream>
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

#include "LoRaGWRadio.h"
#include "LoRaPhy/LoRaPhyPreamble_m.h"
#include "LoRaApp/SimpleLoRaApp.h"

#include "inet/common/ModuleAccess.h"
#include "inet/common/ProtocolTag_m.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"

using namespace std;

namespace flora {

Define_Module(RESSIoTSatelliteMac);

RESSIoTSatelliteMac::~RESSIoTSatelliteMac() {
    cancelAndDelete(eventBroadcastBeacon);
    cancelAndDelete(eventBroadcastVCTS);
    cancelAndDelete(eventListenRTSEnd);
    cancelAndDelete(eventListenDataEnd);
    cancelAndDelete(eventReceiveRTS);
    cancelAndDelete(eventReceiveData);
}


void RESSIoTSatelliteMac::initialize(int stage) {
    MacProtocolBase::initialize(stage);
    if (stage == INITSTAGE_LOCAL) {
        outGate = findGate("upperMgmtOut");

        // subscribe for the information of the carrier sense
        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        radioModule->subscribe(IRadio::transmissionStateChangedSignal, this);

        // subscribe at LoRaGWNIC module level, which contains this module and radio
        // module, the latter is where the signal origins within receiver submodule
        getParentModule()->subscribe("belowSensitivityReception", this);

        // subscribe at system module level, all signal received, i.e. all gateways
        // (precisely, all LoRaGWRadio modules, source of the signal)
        getSimulation()->getSystemModule()->subscribe("LoRaGWRadioReceptionStarted", this);
        getSimulation()->getSystemModule()->subscribe("LoRaGWRadioReceptionFinishedCorrect", this);

        radio = check_and_cast<IRadio *>(radioModule);

        // lora parameters for beacon
        LoRaSF = par("LoRaSF");
        LoRaTP = par("LoRaTP");
        LoRaCF = par("LoRaCF");
        LoRaBW = par("LoRaBW");
        LoRaCR = par("LoRaCR");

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

        this->propDelayData = this->computePropagationDelay(900, 10);

        this->state = BROADCASTING;
        scheduleAt(simTime(), this->eventBroadcastBeacon);
    }
    else if (stage == INITSTAGE_LINK_LAYER) {
        radio->setRadioMode(IRadio::RADIO_MODE_TRANSCEIVER);
    }
}

void RESSIoTSatelliteMac::finish() {
    recordScalar("numBeaconPacketsSent", numBeaconPacketsSent);
    recordScalar("numVCTSPacketsSent", numVCTSPacketsSent);
    recordScalar("numDataPacketsReceived", numDataPacketsReceived);
    for (auto const& entry : this->numDataPacketsReceivedByNodeId) {
        string label = std::string("numDataPacketsReceivedByNodeId[") + std::to_string(entry.first) + std::string("]");
        recordScalar(label.c_str(), entry.second);
    }

    recordScalar("avgDataPacketsPerRound", (double) numDataPacketsReceived / numBeaconPacketsSent);

    // Compute Jain's Fairness Index
    double n = 10;
    double individualNodeSum = 0;
    for (auto const& entry : this->numDataPacketsReceivedByNodeId) {
        individualNodeSum += pow(entry.second, 2);
    }
    double denominator = n * individualNodeSum;
    double numerator = pow(numDataPacketsReceived, 2);

    double jfi = numerator / denominator;
    recordScalar("jainsFairnessIndex", jfi);

    // Compute throughput b/s (bits per second)
    double deltaTimeSeconds = simTime().dbl();
    double bitsPerDataPacket = 63.0;
    double throughputBitsPerSeconds = (numDataPacketsReceived * bitsPerDataPacket) / deltaTimeSeconds;
    recordScalar("throughputBitsPerSeconds", throughputBitsPerSeconds);

    // Compute throughput kb/hr (kilobits per hour)
    double deltaTimeHours = simTime().dbl() / 60.0 / 60.0;
    double kilobitsPerDataPacket = 63.0 / 1000.0;
    double throughputKilobitsPerHour = (numDataPacketsReceived * kilobitsPerDataPacket) / deltaTimeHours;
    recordScalar("throughputKilobitsPerHour", throughputKilobitsPerHour);
}

void RESSIoTSatelliteMac::configureNetworkInterface() {
    MacAddress address = parseMacAddressParameter(par("address"));

    // generate a link-layer address to be used as interface token for IPv6
    networkInterface->setMacAddress(address);

    // capabilities
    networkInterface->setMtu(par("mtu"));
    networkInterface->setMulticast(true);
    networkInterface->setBroadcast(true);
    networkInterface->setPointToPoint(false);
}

void RESSIoTSatelliteMac::handleSelfMessage(cMessage *msg) {
    EV << "Current state: " << this->state << endl;

    switch (this->state) {
        case BROADCASTING: {
            if (msg == this->eventBroadcastBeacon) {
                this->sendBeacon();
            } else if (msg == this->eventBroadcastVCTS) {
                this->sendVCTS();
            }
            break;
        }
        case LISTENING: {
            if (msg == this->eventListenRTSEnd) {
                this->state = BROADCASTING;
                scheduleAt(simTime(), this->eventBroadcastVCTS);
            } else if (msg == this->eventListenDataEnd) {
                this->state = BROADCASTING;
                scheduleAt(simTime(), this->eventBroadcastBeacon);
            } else {
                const auto &frame = check_and_cast<Packet *>(msg)->peekAtFront<RESSIoTFrame>();

                switch (frame->getPktKind()) {
                    case RESSIOT_RTS: {
                        this->receiveRTS(msg);
                        break;
                    }
                    case RESSIOT_DATA: {
                        if (hasGUI())
                            getParentModule()->getParentModule()->bubble("RECEIVED DATA FRAME");

                        this->numDataPacketsReceived++;
                        this->numDataPacketsReceivedByNodeId[frame->getSrcId()]++;

                        delete msg;
                        break;
                    }
                }
            }
            break;
        }
    }
}

void RESSIoTSatelliteMac::handleUpperMessage(cMessage *msg) {}

void RESSIoTSatelliteMac::handleLowerMessage(cMessage *msg) {
    auto pkt = check_and_cast<Packet *>(msg);
    pkt->popAtFront<LoRaPhyPreamble>();
    const auto &frame = pkt->peekAtFront<RESSIoTFrame>();

    // The satellite will only receive RTS and DATA packets from the nodes, all other packets are discarded
    // Note: The two other types of packets are only sent from the satellite anyways so the condition will always be false
    if (frame->getPktKind() != RESSIOT_RTS && frame->getPktKind() != RESSIOT_DATA) {
        delete msg;
        return;
    }

    scheduleAt(simTime(), msg);
}

void RESSIoTSatelliteMac::sendBeacon() {
    // Build beacon frame
    auto packet = new Packet("Beacon");

    auto frame = makeShared<RESSIoTFrame>();
    frame->setPktKind(RESSIOT_BEACON);

    frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
    frame->setTransmitterAddress(this->getAddress());
    frame->setLoRaSF(LoRaSF);
    frame->setLoRaTP(LoRaTP);
    frame->setLoRaCR(LoRaCR);
    frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
    frame->setLoRaCF(inet::units::values::Hz(LoRaCF));

    frame->setChunkLength(B(par("headerLength").intValue()));

    auto reqTag = packet->addTagIfAbsent<MacAddressReq>();
    reqTag->setDestAddress(MacAddress::BROADCAST_ADDRESS);
    reqTag->setSrcAddress(this->getAddress());

    auto protocolTag = packet->addTagIfAbsent<PacketProtocolTag>();
    protocolTag->setProtocol(&Protocol::apskPhy);

    packet->insertAtFront(frame);

    // Broadcast beacon packet to nodes
    sendDown(packet);

    this->numBeaconPacketsSent++;
    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT BEACON");

    // State transition to start listening for nodes sending RTS packets
    this->state = LISTENING;
    double guardedWrx = par("wrx").doubleValue() + par("wrxGuard").doubleValue();
    scheduleAt(simTime() + guardedWrx, this->eventListenRTSEnd);
}

void RESSIoTSatelliteMac::sendVCTS() {
    // If no nodes sent a RTS frame to the satellite then immediately start another reservation phase
    // by broadcasting a new beacon
    if (this->rtsNodeIds.empty()) {
        this->state = BROADCASTING;
        scheduleAt(simTime(), this->eventBroadcastBeacon);
        return;
    }

    // Build VCTS frame
    auto packet = new Packet("VCTS");

    auto frame = makeShared<RESSIoTFrame>();
    frame->setPktKind(RESSIOT_VCTS);
    frame->setCtsCount(this->rtsNodeIds.size());
    for (int i = 0; i < this->rtsNodeIds.size(); i++) {
        frame->setClearToSendIds(i, this->rtsNodeIds[i]);
    }

    frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
    frame->setTransmitterAddress(this->getAddress());
    frame->setLoRaSF(LoRaSF);
    frame->setLoRaTP(LoRaTP);
    frame->setLoRaCR(LoRaCR);
    frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
    frame->setLoRaCF(inet::units::values::Hz(LoRaCF));

    frame->setChunkLength(B(par("headerLength").intValue()));

    auto reqTag = packet->addTagIfAbsent<MacAddressReq>();
    reqTag->setDestAddress(MacAddress::BROADCAST_ADDRESS);
    reqTag->setSrcAddress(this->getAddress());

    auto protocolTag = packet->addTagIfAbsent<PacketProtocolTag>();
    protocolTag->setProtocol(&Protocol::apskPhy);

    packet->insertAtFront(frame);

    // Broadcast VCTS packet to nodes
    sendDown(packet);

    this->numVCTSPacketsSent++;
    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT VCTS FRAME");

    // State transition to start listening for nodes sending data packets
    this->state = LISTENING;
    int guardedPropDelayData = this->propDelayData * 1.2;
    double guardedDrx = (this->rtsNodeIds.size() * guardedPropDelayData) + par("drxGuard").doubleValue();
    scheduleAt(simTime() + guardedDrx, this->eventListenDataEnd);

    // Empty out list of RTS node ids after they have all been added to the VCTS frame
    this->rtsNodeIds.clear();
}

void RESSIoTSatelliteMac::receiveRTS(cMessage *msg) {
    if (hasGUI())
        getParentModule()->getParentModule()->bubble("RECEIVED RTS FRAME");

    const auto &frame = check_and_cast<Packet *>(msg)->peekAtFront<RESSIoTFrame>();

    int nodeId = frame->getSrcId();
    this->rtsNodeIds.push_back(nodeId);

    delete msg;
}

void RESSIoTSatelliteMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) {
    Enter_Method_Silent();
    if (signalID == IRadio::transmissionStateChangedSignal) {
        IRadio::TransmissionState newRadioTransmissionState = (IRadio::TransmissionState)value;
        transmissionState = newRadioTransmissionState;
    }
}

double RESSIoTSatelliteMac::computePropagationDelay(double packetLenBits, int SF) {
    double PL = packetLenBits / 8;       // Packect Length of PHYpayload [bytes]  //64;//uniform(24, 65);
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
    double numSymbols_Header_codedPHYPayload_codedPayloadCRC = 8 + max(value_cmp_1, value_cmp_2); // Number of symbols from coded payload plus 8 symbols from Header
    double numSymbols_Preamble = (n_preamble + 4.25);                                             // El "n_preamble" para LoRa es el número de símbolos que representa el preambulo.

    double T_Header_codedPHYPayload_codedPayloadCRC = numSymbols_Header_codedPHYPayload_codedPayloadCRC * T_sym;
    double T_Preamble = numSymbols_Preamble * T_sym;                                              // Preamble duration

    return T_Preamble + T_Header_codedPHYPayload_codedPayloadCRC;                                  // Time on air of frame LoRa for current transmission [seg]
}


MacAddress RESSIoTSatelliteMac::getAddress() {
    return address;
}

}
