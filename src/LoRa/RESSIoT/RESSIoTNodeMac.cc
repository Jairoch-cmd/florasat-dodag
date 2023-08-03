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

#include "RESSIoTNodeMac.h"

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

Define_Module(RESSIoTNodeMac);

RESSIoTNodeMac::~RESSIoTNodeMac() {
    cancelAndDelete(eventListenBeacon);
    cancelAndDelete(eventListenVCTS);
    cancelAndDelete(eventSleep);
    cancelAndDelete(eventSleepWrxEnd);
    cancelAndDelete(eventSleepDrxEnd);
    cancelAndDelete(eventSleepRTSEnd);
    cancelAndDelete(eventSendRTS);
    cancelAndDelete(eventSleepDataEnd);
    cancelAndDelete(eventSendData);
    cancelAndDelete(eventReserve);
}

void RESSIoTNodeMac::initialize(int stage) {
    MacProtocolBase::initialize(stage);
    if (stage == INITSTAGE_LOCAL) {
        this->dataPacketDelaySignal = registerSignal("dataPacketDelays");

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

        double rtsTransmissionDelay = this->computeTimeOnAir(par("rtsPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->rtsTimeSlot = rtsTransmissionDelay + propagationDelay + propDelayGuard;

        this->state = LISTENING;
        scheduleAt(simTime(), this->eventListenBeacon);
    } else if (stage == INITSTAGE_LINK_LAYER) {
        this->radio->setRadioMode(IRadio::RADIO_MODE_RECEIVER);
    }
}

void RESSIoTNodeMac::finish() {
    recordScalar("numRTSPacketsSent", numRTSPacketsSent);

    recordScalar("rtsPacketTime", this->rtsTimeSlot);
}

void RESSIoTNodeMac::configureNetworkInterface() {
    networkInterface->setMacAddress(address);

    // capabilities
    networkInterface->setMtu(par("mtu"));
    networkInterface->setMulticast(true);
    networkInterface->setBroadcast(true);
    networkInterface->setPointToPoint(false);
}

void RESSIoTNodeMac::handleSelfMessage(cMessage *msg) {
    EV << "Current state: " << this->state << endl;

    switch (this->state) {
        case LISTENING: {
            if (msg == this->eventListenBeacon || msg == this->eventListenVCTS) {
                this->radio->setRadioMode(IRadio::RADIO_MODE_RECEIVER);
            } else {
                const auto &frame = check_and_cast<Packet *>(msg)->peekAtFront<RESSIoTFrame>();
                switch (frame->getPktKind()) {
                    case RESSIOT_BEACON: {
                        this->receiveBeacon(msg);
                        break;
                    }
                    case RESSIOT_VCTS: {
                        this->receiveVCTS(msg);
                        break;
                    }
                }
            }

            break;
        }
        case RESERVING: {
            if (msg == this->eventReserve) {
                this->reserve();
            }

            break;
        }
        case SLEEPING: {
            if (msg == this->eventSleepWrxEnd) {
                this->state = LISTENING;
                scheduleAt(simTime(), this->eventListenVCTS);
            } else if(msg == this->eventSleepDrxEnd) {
                this->state = LISTENING;
                scheduleAt(simTime(), this->eventListenBeacon);
            } else if(msg == this->eventSleepRTSEnd) {
                this->state = TRANSMITTING;
                scheduleAt(simTime(), this->eventSendRTS);
            } else if (msg == this->eventSleepDataEnd) {
                this->state = TRANSMITTING;
                scheduleAt(simTime(), this->eventSendData);
            } else if (msg == this->eventSleep) {
                this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);
            }

            break;
        }
        case TRANSMITTING: {
            if (msg == this->eventSendRTS) {
                this->sendRTS();
            } else if (msg == this->eventSendData) {
                this->sendData();
            }

            break;
        }
    }
}

void RESSIoTNodeMac::handleUpperMessage(cMessage *msg) {
    // Store packet from app layer in queue, packets are only send from device during transmission phase
    auto pkt = check_and_cast<Packet *>(msg);
    pkt->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);
    auto pktEncap = encapsulate(pkt);

    this->txQueue->enqueuePacket(pktEncap);
}

void RESSIoTNodeMac::handleLowerMessage(cMessage *msg) {
    auto pkt = check_and_cast<Packet *>(msg);
    const auto &frame = pkt->peekAtFront<RESSIoTFrame>();

    // The node will only receive BEACON and VCTS packets from the satellite, all other packets are discarded
    if (frame->getPktKind() != RESSIOT_BEACON && frame->getPktKind() != RESSIOT_VCTS) {
        delete msg;
        return;
    }

    scheduleAt(simTime(), msg);
}

void RESSIoTNodeMac::reserve() {
    // Go to sleep until time slot for RTS
    this->state = SLEEPING;
    scheduleAt(simTime(), this->eventSleep);

    // Select time slot and schedule wake up to send RTS packet based on an inverse exponential distribution
    // then cap value to a maximum and finally clamp the time to the nearest slot
    double maxBackOff = par("wrx").doubleValue();
    double sample = exponential(maxBackOff * par("alpha").doubleValue());
    sample = std::min(sample, maxBackOff);
    sample = maxBackOff - sample;

    double miniSlot = this->rtsTimeSlot * par("miniSlotMultiplier").doubleValue();
    double timeSlot = miniSlot * round(sample / miniSlot);
    timeSlot = std::min(timeSlot, par("wrx").doubleValue() - this->rtsTimeSlot);
    scheduleAt(simTime() + timeSlot, this->eventSleepRTSEnd);

    // Wake up at end of Wrx time period to start listening for VCTS frame
    scheduleAt(simTime() + par("wrx"), this->eventSleepWrxEnd);
}

void RESSIoTNodeMac::receiveBeacon(cMessage *msg) {
    this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("RECEIVED BEACON FRAME");

    const auto &frame = check_and_cast<Packet *>(msg)->peekAtFront<RESSIoTFrame>();
    this->satelliteAddr = frame->getTransmitterAddress();

    // We only want to attempt to reserve a slot to send our RTS frame if we have some data to send
    // if there is not data just sleep the entire Wrx period
    if (this->txQueue->isEmpty()) {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);
        scheduleAt(simTime() + par("wrx"), this->eventSleepWrxEnd);
    } else {
        this->state = RESERVING;
        scheduleAt(simTime(), this->eventReserve);
    }

    delete msg;
}

void RESSIoTNodeMac::receiveVCTS(cMessage *msg) {
    this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("RECEIVED VCTS FRAME");

    const auto &frame = check_and_cast<Packet *>(msg)->peekAtFront<RESSIoTFrame>();

    int ctsCount = frame->getCtsCount();
    // Check if the current nodes id is found in the VCTS frame and record its position if
    // it is there. The position will be used to decide its order to transmit its data frame
    bool inFrame = false;
    int pos = -1;
    for (int i = 0; i < ctsCount; i++) {
        if (frame->getClearToSendIds(i) == this->getId()) {
            inFrame = true;
            pos = i;
            break;
        }
    }

    if (inFrame) {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);

        // Wake up when its our turn to send data
        double timeSlot = pos * this->dataTimeSlot;
        scheduleAt(simTime() + timeSlot, this->eventSleepDataEnd);

        // Wake up at end of transmission phase
        double drx = ctsCount * this->dataTimeSlot;
        scheduleAt(simTime() + drx, this->eventSleepDrxEnd);
    } else {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);

        // Wake up at end of transmission phase
        double drx = ctsCount * this->dataTimeSlot;
        scheduleAt(simTime() + drx, this->eventSleepDrxEnd);
    }

    delete msg;
}

void RESSIoTNodeMac::sendRTS() {
    this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

    // Build RTS frame
    auto rtsPacket = new Packet("RTS");
    auto frame = makeShared<RESSIoTFrame>();
    frame->setPktKind(RESSIOT_RTS);
    frame->setSrcId(this->getId());

    frame->setReceiverAddress(this->satelliteAddr);
    frame->setTransmitterAddress(this->getAddress());
    frame->setLoRaSF(LoRaSF);
    frame->setLoRaTP(LoRaTP);
    frame->setLoRaCR(LoRaCR);
    frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
    frame->setLoRaCF(inet::units::values::Hz(LoRaCF));

    frame->setChunkLength(b(par("rtsPacketLenBits").intValue()));

    // Set frame tags
    auto protocolTag = rtsPacket->addTagIfAbsent<PacketProtocolTag>();
    protocolTag->setProtocol(&Protocol::apskPhy);

    rtsPacket->addTagIfAbsent<LoRaTag>();

    // Transmit packet
    rtsPacket->insertAtFront(frame);

    sendDown(rtsPacket);

    this->numRTSPacketsSent++;
    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT RTS FRAME");
}

void RESSIoTNodeMac::sendData() {
    this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

    this->popTxQueue();

    // Update frame to use current satellite MAC address, this avoids the address being set
    // while the packet is in the queue and the satellite overhead changes leaving it with
    // the wrong MAC address
    auto frameCopy = currentTxFrame->dup();
    auto framePart = frameCopy->removeAtFront<RESSIoTFrame>();
    framePart->setReceiverAddress(this->satelliteAddr);

    double packetDelay = simTime().dbl() - framePart->getQueuedAt();
    emit(this->dataPacketDelaySignal, packetDelay);

    frameCopy->insertAtFront(framePart);

    sendDown(frameCopy);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT DATA FRAME");

    this->deleteCurrentTxFrame();
}

void RESSIoTNodeMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details)
{
    Enter_Method_Silent();
    if (signalID == IRadio::transmissionStateChangedSignal) {
        IRadio::TransmissionState newRadioTransmissionState = (IRadio::TransmissionState)value;
        if (transmissionState == IRadio::TRANSMISSION_STATE_TRANSMITTING && newRadioTransmissionState == IRadio::TRANSMISSION_STATE_IDLE) {
                this->state = SLEEPING;
                scheduleAt(simTime(), this->eventSleep);
        }
        transmissionState = newRadioTransmissionState;
    }
}

Packet *RESSIoTNodeMac::encapsulate(Packet *msg) {
    msg->setArrival(msg->getArrivalModuleId(), msg->getArrivalGateId());

    auto frame = makeShared<RESSIoTFrame>();
    frame->setPktKind(RESSIOT_DATA);
    frame->setSrcId(this->getId());

    // The receiver address is defined layer when the packet is being sent out in case the satellite overhead
    // changes while the packet is in the queue
    frame->setTransmitterAddress(this->getAddress());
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

MacAddress RESSIoTNodeMac::getAddress() {
    return address;
}

}
