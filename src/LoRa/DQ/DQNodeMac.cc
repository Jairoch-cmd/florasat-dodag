//
// Copyright (C) 2016 OpenSim Ltd.
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with this program; if not, see <http://www.gnu.org/licenses/>.
//

#include "DQNodeMac.h"

#include <iostream>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <iostream>
#include <openssl/evp.h>
#include <openssl/conf.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <cmath>

#include "inet/common/ModuleAccess.h"
#include "inet/linklayer/common/Ieee802Ctrl.h"
#include "inet/linklayer/common/UserPriority.h"
#include "inet/linklayer/common/MacAddressTag_m.h"
#include "inet/linklayer/csmaca/CsmaCaMac.h"
#include "inet/common/ProtocolTag_m.h"
#include "inet/linklayer/common/InterfaceTag_m.h"
#include "inet/networklayer/common/L3AddressTag_m.h"
#include "inet/transportlayer/common/L4PortTag_m.h"
#include "inet/transportlayer/contract/udp/UdpControlInfo_m.h"
#include "inet/networklayer/common/L3AddressResolver.h"
#include "inet/common/ModuleAccess.h"
#include "inet/applications/base/ApplicationPacket_m.h"
#include "inet/networklayer/common/L3Tools.h"
#include "inet/networklayer/ipv4/Ipv4Header_m.h"
#include "LoRa/LoRaTagInfo_m.h"


namespace flora {

Define_Module(DQNodeMac);

DQNodeMac::~DQNodeMac() {
    cancelAndDelete(eventFrameStart);
    cancelAndDelete(eventReserveSlot);
    cancelAndDelete(eventTransmitARS);
    cancelAndDelete(eventTransmitData);
    cancelAndDelete(eventTransmitDataEnd);
    cancelAndDelete(eventListenFBP);
}

void DQNodeMac::initialize(int stage) {
    MacProtocolBase::initialize(stage);
    if (stage == INITSTAGE_LOCAL) {
        // subscribe for the information of the carrier sense
        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        radioModule->subscribe(IRadio::transmissionStateChangedSignal, this);
        radio = check_and_cast<IRadio *>(radioModule);

        // LoRa parameters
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

        txQueue = check_and_cast<queueing::IPacketQueue *>(getSubmodule("queue"));

        double satelliteAltitude = 600.0 * 1000; // meters
        double propagationSpeed = 299792458.0; // Speed of light m/s
        double propagationDelay = satelliteAltitude / propagationSpeed;

        double propDelayGuard = par("propDelayGuard").doubleValue();

        double dataTransmissionDelay = this->computeTimeOnAir(par("dataPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->dataTimeSlot = dataTransmissionDelay + propagationDelay + propDelayGuard;

        double arsTransmissionDelay = this->computeTimeOnAir(par("arsPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->arsTimeSlot = arsTransmissionDelay + propagationDelay + propDelayGuard;

        double fbpTransmissionDelay = this->computeTimeOnAir(par("fbpPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->fbpTimeSlot = fbpTransmissionDelay + propagationDelay + propDelayGuard;

        this->state = IDLE;
        scheduleAt(simTime(), this->eventFrameStart);
    } else if (stage == INITSTAGE_LINK_LAYER) {
        this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);
    }
}

void DQNodeMac::finish() {
    recordScalar("numARSPacketsSent", numARSPacketsSent);
    for (int i = 0; i < 5; i++) {
        recordScalar((std::string("contentionSlotNumbers") + std::to_string(i)).c_str(), contentionSlotNumbers[i]);
    }

    recordScalar("numDataPacketsSent", this->dataPacketsSent);

    EV << "Sat: DTQ: " << this->dtqLen << " CRQ: " << this->crqLen << endl;

//    double transmissionSlotOffset = this->dtqPoss.front() * this->dataTimeSlot;
//    EV << transmissionSlotOffset << endl;
    for (auto index : this->dtqPoss) {
        EV << "index: " << index << endl;
    }
    EV << this->dataPacketsSent << endl;
    for (auto index : this->oldDTQ) {
        EV << "index: " << index << endl;
    }

}

void DQNodeMac::configureNetworkInterface() {
    networkInterface->setMacAddress(address);

    // capabilities
    networkInterface->setMtu(par("mtu"));
    networkInterface->setMulticast(true);
    networkInterface->setBroadcast(true);
    networkInterface->setPointToPoint(false);
}

void DQNodeMac::handleSelfMessage(cMessage *msg) {
    switch (this->state) {
        case IDLE: {
            if (msg == this->eventFrameStart) {
                // In all cases schedule the bound for the listening period for the FBP
                double contentionPhaseDuration = par("numContentionSlots").intValue() * this->arsTimeSlot;
                double transmissionPhaseDuration = std::min((double) this->dtqLen, (double) par("numTransmissions").intValue()) * this->dataTimeSlot;
                double feedbackPhaseStartTime = contentionPhaseDuration + transmissionPhaseDuration;

                scheduleAt(simTime() + feedbackPhaseStartTime, this->eventListenFBP);

                if (!this->dtqPoss.empty() && this->dtqPoss.front() < par("numTransmissions").intValue()) {
                    this->state = TRANSMITTING_DATA;
                    
                    for (auto& index : this->dtqPoss) {
                        if (index < par("numTransmissions").intValue()) {
                            double transmissionSlotOffset = index * this->dataTimeSlot;

                            cMessage *event = new cMessage((std::string("Transmit_Data") + std::to_string(index)).c_str());
                            event->setKind(42);
                            scheduleAt(simTime() + contentionPhaseDuration + transmissionSlotOffset, event);
                        }
                    }
                } else if ((this->dtqPoss.size() < this->txQueue->getNumPackets()) && (this->crqPos == -1 || this->crqPos == 0) && (this->dtqPoss.size() < par("numQueueIndexes").intValue())) {
                    this->state = RESERVING;
                    scheduleAt(simTime(), this->eventReserveSlot);
                } else {
                    this->state = LISTENING_FBP;
                }
            }

            break;
        }
        case RESERVING: {
            if (msg == this->eventReserveSlot) {
                this->reserveSlot();
            }

            break;
        }
        case TRANSMITTING_ARS: {
            if (msg == this->eventTransmitARS) {
                this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

                // The position can either be -1 if it was never in the CRQ or 0 if it is in the queue
                // now that it has sent the ARS packet in either case it won't be in the queue and so
                // we can set its position to -1
                this->crqPos = -1;

                // Build ARS frame
                auto packet = new Packet("ARS");
                auto frame = makeShared<DQFrame>();
                frame->setKind(DQ_ARS);
                frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
                frame->setTransmitterAddress(this->getAddress());
                frame->setLoRaSF(LoRaSF);
                frame->setLoRaTP(LoRaTP);
                frame->setLoRaCR(LoRaCR);
                frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
                frame->setLoRaCF(inet::units::values::Hz(LoRaCF));
                frame->setChunkLength(b(par("arsPacketLenBits").intValue()));

                // Set frame tags
                auto protocolTag = packet->addTagIfAbsent<PacketProtocolTag>();
                protocolTag->setProtocol(&Protocol::apskPhy);

                packet->addTagIfAbsent<LoRaTag>();

                packet->insertAtFront(frame);

                sendDown(packet);

                this->numARSPacketsSent++;
                if (hasGUI()) getParentModule()->getParentModule()->bubble("SENT ARS FRAME");

                this->state = LISTENING_FBP;
            }

            break;
        }
        case TRANSMITTING_DATA: {
            if (msg->getKind() == 42) {
                this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

                this->popTxQueue();

                auto frameCopy = currentTxFrame->dup();
                sendDown(frameCopy);

                if (hasGUI()) getParentModule()->getParentModule()->bubble("SENT DATA FRAME");

                this->dataPacketsSent++;

                this->deleteCurrentTxFrame();

                // Since we are sending the data packet we can now take this node out of the transmission queue
                this->dtqPoss.erase(this->dtqPoss.begin());

                this->state = LISTENING_FBP;
            }

            break;
        }
        case LISTENING_FBP: {
            if (msg->getKind() == 42) {
                this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

                this->popTxQueue();

                auto frameCopy = currentTxFrame->dup();
                sendDown(frameCopy);

                if (hasGUI()) getParentModule()->getParentModule()->bubble("SENT DATA FRAME");

                this->dataPacketsSent++;

                this->deleteCurrentTxFrame();

                // Since we are sending the data packet we can now take this node out of the transmission queue
                this->dtqPoss.erase(this->dtqPoss.begin());

                this->state = LISTENING_FBP;
            } else if (msg == this->eventListenFBP) {
                this->radio->setRadioMode(IRadio::RADIO_MODE_RECEIVER);
            } else {
                this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);

                int numTransmissions = (int) std::min((double) this->dtqLen, (double) par("numTransmissions").intValue());
                // Decrement DTQ and CRQ lengths
                this->crqLen = std::max(this->crqLen - 1, 0);

                auto pkt = check_and_cast<Packet *>(msg);
                const auto &frame = pkt->peekAtFront<DQFrame>();

                // The contention slot will be -1 if no ARS packet was sent during this frame
                bool sentARS = this->contentionSlot != -1;
                if (sentARS) {
                    auto slotKind = frame->getContentionSlots(this->contentionSlot);

                    switch (slotKind) {
                    case DQ_SUCCESS: {
                        // Compute number of success slots before you
                        int numSuccessSlotsBefore = 0;
                        for (int i = 0; i < this->contentionSlot; i++) {
                            if (frame->getContentionSlots(i) == DQ_SUCCESS) {
                                numSuccessSlotsBefore++;
                            }
                        }

                        this->dtqPoss.push_back(this->dtqLen + numSuccessSlotsBefore);


                        break;
                    }
                    case DQ_COLLISION: {
                        // Compute number of collision slots before you
                        int numCollisionSlotsBefore = 0;
                        for (int i = 0; i < this->contentionSlot; i++) {
                            if (frame->getContentionSlots(i) == DQ_COLLISION) {
                                numCollisionSlotsBefore++;
                            }
                        }

                        this->crqPos = this->crqLen + numCollisionSlotsBefore;

                        break;
                    }
                    case DQ_EMPTY: {
                        // error
                        break;
                    }
                    }
                } else if (this->crqPos != -1) {
                    this->crqPos -= 1;
                }

                for (auto& it : this->dtqPoss) {
                    it -= numTransmissions;
                }

                this->dtqLen = std::max((int)(this->dtqLen - numTransmissions), 0);

                // Compute new DTQ length
                int numSuccessSlots = 0;
                for (int i = 0; i < frame->getContentionSlotsArraySize(); i++) {
                    if (frame->getContentionSlots(i) == DQ_SUCCESS) {
                        numSuccessSlots++;
                    }
                }
                this->dtqLen += numSuccessSlots;

                // Compute new CRQ length
                int numCollisionSlots = 0;
                for (int i = 0; i < frame->getContentionSlotsArraySize(); i++) {
                    if (frame->getContentionSlots(i) == DQ_COLLISION) {
                        numCollisionSlots++;
                    }
                }
                this->crqLen += numCollisionSlots;

                EV << "Node: DTQ: " << this->dtqLen << " CRQ: " << this->crqLen << endl;
                EV << "Num transmissions " << numTransmissions << endl;

                this->contentionSlot = -1;

                this->state = IDLE;
                scheduleAt(simTime(), this->eventFrameStart);

                delete msg;
            }

            break;
        }
    }
}

void DQNodeMac::handleUpperMessage(cMessage *msg) {
    // Store packet from app layer in queue, packets are only send from device during transmission phase
    auto pkt = check_and_cast<Packet *>(msg);
    pkt->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);
    auto pktEncap = encapsulate(pkt);

    this->txQueue->enqueuePacket(pktEncap);
}

void DQNodeMac::handleLowerMessage(cMessage *msg) {
    auto pkt = check_and_cast<Packet *>(msg);
    const auto &frame = pkt->peekAtFront<DQFrame>();

    if (frame->getKind() == DQ_FBP) {
        scheduleAt(simTime(), msg);
    } else {
        delete msg;
    }
}

void DQNodeMac::reserveSlot() {
    double contentionSlotOffset;
    if (strcmp(par("distribution").stringValue(), "uniform") == 0) {
        int contentionSlot = intuniform(0, par("numContentionSlots").intValue() - 1);
        this->contentionSlot = contentionSlot;

        double slotDuration = this->arsTimeSlot;
        contentionSlotOffset = contentionSlot * slotDuration;
    } else if (strcmp(par("distribution").stringValue(), "exponential") == 0) {
        double slotDuration = this->arsTimeSlot;
        double maxDuration = slotDuration * par("numContentionSlots").intValue();

        double sample = exponential(maxDuration * par("alpha").doubleValue());
        sample = std::min(sample, maxDuration);
        sample = maxDuration - sample;
        sample = slotDuration * std::floor(sample / slotDuration);

        contentionSlotOffset = std::min(sample, maxDuration - slotDuration);

        this->contentionSlot = (int) (contentionSlotOffset / slotDuration);
    }

    this->contentionSlotNumbers[this->contentionSlot]++;

    this->state = TRANSMITTING_ARS;
    scheduleAt(simTime() + contentionSlotOffset, this->eventTransmitARS);
}

void DQNodeMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details)
{
    Enter_Method_Silent();
    if (signalID == IRadio::transmissionStateChangedSignal) {
        IRadio::TransmissionState newRadioTransmissionState = (IRadio::TransmissionState)value;
        if (transmissionState == IRadio::TRANSMISSION_STATE_TRANSMITTING && newRadioTransmissionState == IRadio::TRANSMISSION_STATE_IDLE) {
            this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);
        }
        transmissionState = newRadioTransmissionState;
    }
}

Packet *DQNodeMac::encapsulate(Packet *msg) {
    msg->setArrival(msg->getArrivalModuleId(), msg->getArrivalGateId());

    auto frame = makeShared<DQFrame>();
    frame->setKind(DQ_DATA);
    frame->setTransmitterAddress(this->getAddress());
    frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
    frame->setLoRaSF(LoRaSF);
    frame->setLoRaTP(LoRaTP);
    frame->setLoRaCR(LoRaCR);
    frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
    frame->setLoRaCF(inet::units::values::Hz(LoRaCF));

    frame->setQueuedAt(simTime().dbl());

    frame->setChunkLength(b(par("dataPacketLenBits").intValue() - 80));

    msg->insertAtFront(frame);

    return msg;
}

double DQNodeMac::computePropagationDelay() {
    double PL = (double) 63;
    int SF = 10;
    int num_channelOrthogonal = SF - 7;

    const int BW = 125e3;
    const double CR = 1;

    const int n_preamble = 8;
    const bool IH = 0;
    const bool CRC = 1;
    const int SW = 8;

    bool DE = 0;
    if( BW == 125e3 )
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


    double T_sym = pow(2,SF) / BW;

    double CodingRate = 4 /(CR + 4);

    double N = 8*PL - 4*SF + 28 + 16*CRC - 20*IH;
    double D = 4*(SF - 2*DE);
    double value_cmp_1 = ceil( N/D )*(CR + 4);
    double value_cmp_2 = 0;
    double numSymbols_Header_codedPHYPayload_codedPayloadCRC = 8 + std::max(value_cmp_1, value_cmp_2);
    double numSymbols_Preamble = (n_preamble + 4.25);

    double T_Header_codedPHYPayload_codedPayloadCRC = numSymbols_Header_codedPHYPayload_codedPayloadCRC * T_sym;
    double T_Preamble = numSymbols_Preamble * T_sym;

    return T_Preamble + T_Header_codedPHYPayload_codedPayloadCRC;
}


MacAddress DQNodeMac::getAddress() {
    return address;
}

}
