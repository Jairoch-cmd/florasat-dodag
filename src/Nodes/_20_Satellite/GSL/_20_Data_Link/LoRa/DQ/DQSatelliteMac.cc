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

        this->fbpPacketLenBits = par("numContentionSlots").intValue() * 8 + 8;

        double satelliteAltitude = 600.0 * 1000; // meters
        double propagationSpeed = 299792458.0; // Speed of light m/s
        double propagationDelay = satelliteAltitude / propagationSpeed;

        double propDelayGuard = par("propDelayGuard").doubleValue();

        double dataTransmissionDelay = this->computeTimeOnAir(par("dataPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->dataTimeSlot = dataTransmissionDelay + propagationDelay + propDelayGuard;

        double arsTransmissionDelay = this->computeTimeOnAir(par("arsPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->arsTimeSlot = arsTransmissionDelay + propagationDelay + propDelayGuard;

        double fbpTransmissionDelay = this->computeTimeOnAir(this->fbpPacketLenBits, par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->fbpTimeSlot = fbpTransmissionDelay + propagationDelay + propDelayGuard;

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

    recordScalar("dataPacketTime", this->dataTimeSlot);
    recordScalar("arsPacketTime", this->arsTimeSlot);
    recordScalar("fbpPacketTime", this->fbpTimeSlot);

    recordScalar("fbpPacketLenBits", this->fbpPacketLenBits);

    recordScalar("totalPacketDelay", this->totalPacketDelay);

    for (int i = 0; i < this->dtqLengths.size(); i++) {
        std::string label = std::string("dtqLength[") + std::to_string(i) + std::string("]");
        recordScalar(label.c_str(), this->dtqLengths[i]);
    }

    for (int i = 0; i < this->crqLengths.size(); i++) {
        std::string label = std::string("crqLength[") + std::to_string(i) + std::string("]");
        recordScalar(label.c_str(), this->crqLengths[i]);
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

                this->dtqLengths.push_back(this->dtqLen);
                this->crqLengths.push_back(this->crqLen);

                // Record the current start time for this round of ARS messages, this will be used
                // to compute the elapsed time so we can figure out which contention slot a message
                // was sent in
                this->listenARSStartTime = simTime();

                double listenARSEndTime = par("numContentionSlots").intValue() * this->arsTimeSlot;
                scheduleAt(simTime() + listenARSEndTime, this->eventListenARSEnd);

                // Instantiate FBP
                auto frame = makeShared<DQFrame>();
                frame->setKind(DQ_FBP);
                frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
                frame->setTransmitterAddress(this->getAddress());
                frame->setLoRaSF(LoRaSF);
                frame->setLoRaTP(LoRaTP);
                frame->setLoRaCR(LoRaCR);
                frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
                frame->setLoRaCF(inet::units::values::Hz(LoRaCF));
                frame->setChunkLength(b(this->fbpPacketLenBits));

                this->currentFBP = frame;
            } else if (msg == this->eventListenARSEnd) {
                // If there are any nodes in the data transmission queue we will listen to the next one, otherwise we can
                // skip that part of the frame and immediately broadcast the feedback packet
                this->state = LISTENING_DATA;

                if (this->dtqLen > 0) {
                    scheduleAt(simTime(), this->eventListenDataStart);
                }

                double transmissionPhaseDuration = std::min((double) this->dtqLen, (double) par("numTransmissions").intValue()) * this->dataTimeSlot;

                scheduleAt(simTime() + transmissionPhaseDuration, this->eventListenDataEnd);

                double feedbackPhaseOffset = transmissionPhaseDuration + par("ifsGuard").doubleValue();
                scheduleAt(simTime() + feedbackPhaseOffset, this->eventBroadcastFBP);
            } else if (msg == this->eventARSSuccess || msg == this->eventARSCollision) {
                // Compute current contention slot by converting elapsed time to slot index
                double relativeElapsedTime = simTime().dbl() - this->listenARSStartTime.dbl();
                int slot = std::floor(relativeElapsedTime / this->arsTimeSlot);

                // Compute contention slot kind from event
                SlotKind slotKind;
                if (msg == this->eventARSSuccess) slotKind = DQ_SUCCESS;
                if (msg == this->eventARSCollision) slotKind = DQ_COLLISION;

                // Update feedback packet
                this->currentFBP->setContentionSlots(slot, slotKind);
            } else {
                // We assume any other message sent in this state is an ARS packet from a node
                delete msg;
            }

            break;
        }
        case LISTENING_DATA: {
            if (msg == this->eventListenDataStart) {
                radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_RECEIVER);
            } else if (msg == this->eventListenDataEnd) {
                this->state = BROADCASTING_FBP;
            } else {
                // This will be a data packet coming from a node during the collision-free data slot
                if (hasGUI()) getParentModule()->getParentModule()->bubble("RECEIVED DATA FRAME");
                this->numDataPacketsReceived++;

                auto pkt = check_and_cast<Packet *>(msg);
                const auto &frame = pkt->peekAtFront<DQFrame>();
                this->numDataPacketsReceivedByNodeId[frame->getTransmitterAddress().str()]++;

                double packetDelay = simTime().dbl() - frame->getQueuedAt();
                this->totalPacketDelay += packetDelay;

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

                int numTransmissions = (int) std::min((double) this->dtqLen, (double) par("numTransmissions").intValue());

                // Decrement DTQ and CRQ lengths
                this->dtqLen = std::max(this->dtqLen - numTransmissions, 0);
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

                double listenARSStartTime = this->fbpTimeSlot;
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
        scheduleAt(simTime(), msg);
    } else {
        delete msg;
    }
}

void DQSatelliteMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) {
    Enter_Method_Silent();

    double listenARSEndTime = par("numContentionSlots").intValue() * this->arsTimeSlot;
    bool isContentionSlot = simTime() < this->listenARSStartTime + listenARSEndTime;
    if (isContentionSlot) {
        const char *signalName = getSignalName(signalID);
        if (strcmp(signalName, "LoRaGWRadioReceptionFinishedCorrect") == 0 && (int) value == par("satIndex").intValue()) {
            scheduleAt(simTime(), this->eventARSSuccess);
        } else if (strcmp(signalName, "LoRaGWRadioReceptionFinishedIgnoring") == 0 && (int) value == par("satIndex").intValue()) {
            scheduleAt(simTime(), this->eventARSCollision);
        }
    }
}

MacAddress DQSatelliteMac::getAddress() {
    return address;
}

}
