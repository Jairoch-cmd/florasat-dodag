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

#include "RESSIoTNodeMac.h"
#include "LoRaTagInfo_m.h"
#include "LoRaMacFrame_m.h"


using namespace std;

namespace flora {

Define_Module(RESSIoTNodeMac);

RESSIoTNodeMac::~RESSIoTNodeMac() {
    cancelAndDelete(eventListenBeacon);
    cancelAndDelete(eventListenVCTS);
    cancelAndDelete(eventSleep);
    cancelAndDelete(eventSleepWrxEnd);
    cancelAndDelete(eventSleepTrxEnd);
    cancelAndDelete(eventSleepRTSEnd);
    cancelAndDelete(eventSendRTS);
    cancelAndDelete(eventSleepDataEnd);
    cancelAndDelete(eventSendData);
    cancelAndDelete(eventReserve);
}

void RESSIoTNodeMac::initialize(int stage) {
    MacProtocolBase::initialize(stage);
    if (stage == INITSTAGE_LOCAL) {
        headerLength = par("headerLength");

        // subscribe for the information of the carrier sense
        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        radioModule->subscribe(IRadio::receptionStateChangedSignal, this);
        radioModule->subscribe(IRadio::transmissionStateChangedSignal, this);
        radioModule->subscribe(LoRaRadio::droppedPacket, this);
        radio = check_and_cast<IRadio *>(radioModule);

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

        this->state = LISTENING;
        scheduleAt(simTime(), this->eventListenBeacon);
    } else if (stage == INITSTAGE_LINK_LAYER) {
        this->radio->setRadioMode(IRadio::RADIO_MODE_RECEIVER);
        macDPAD = registerSignal("macDPAD");
        macDPADOwnTraffic = registerSignal("macDPADOwnTraffic");
    }

}

void RESSIoTNodeMac::finish() {}

void RESSIoTNodeMac::configureNetworkInterface() {
    //NetworkInterface *e = new NetworkInterface(this);

    // data rate
    networkInterface->setDatarate(bitrate);
    networkInterface->setMacAddress(address);

    // capabilities
    //interfaceEntry->setMtu(par("mtu"));
    networkInterface->setMtu(std::numeric_limits<int>::quiet_NaN());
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
            } else if(msg == this->eventSleepTrxEnd) {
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

void RESSIoTNodeMac::handleUpperMessage(cMessage *msg)
{
    // Store packet from app layer in queue, packets are only send from device during transmission phase
    auto pkt = check_and_cast<Packet *>(msg);
    pkt->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);
    auto pktEncap = encapsulate(pkt);

    this->txQueue->enqueuePacket(pktEncap);
}

void RESSIoTNodeMac::handleLowerMessage(cMessage *msg)
{
    auto pkt = check_and_cast<Packet *>(msg);
    const auto &frame = pkt->peekAtFront<RESSIoTFrame>();

    if (frame->getReceiverAddress() != address && frame->getReceiverAddress() != MacAddress::BROADCAST_ADDRESS) {
        delete msg;
        return;
    }

    scheduleAt(simTime(), msg);
}

void RESSIoTNodeMac::reserve() {
    int wrx = 60;

    // Select time slot, TODO use a reverse exponential probability distribution, whose mean u is calculated by u = a x Tw
    int timeSlot = uniform(0, wrx-5);

    // Go to sleep until time slot for RTS
    this->state = SLEEPING;
    scheduleAt(simTime(), this->eventSleep);

    // Wake up at time slot to send RTS
    scheduleAt(simTime() + timeSlot, this->eventSleepRTSEnd);

    // Wake up at end of Wrx time period
    scheduleAt(simTime() + wrx, this->eventSleepWrxEnd);
}

void RESSIoTNodeMac::receiveBeacon(cMessage *msg) {
    this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("RECEIVED BEACON FRAME");

    const auto &frame = check_and_cast<Packet *>(msg)->peekAtFront<RESSIoTFrame>();
    this->satelliteAddr = frame->getTransmitterAddress();

    if (this->txQueue->isEmpty()) {
        int wrx = 60;

        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);
        scheduleAt(simTime() + wrx, this->eventSleepWrxEnd);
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

    int ctsCount = frame->getClearToSendIdsArraySize();
    // Check if the current satellite MAC address is found in the VCTS frame and record its position if
    // it is there. The position will be used to decide its order to transmit its data frame
    bool inFrame = false;
    int pos = -1;
    for (int i = 0; i < ctsCount; i++) {
        if (frame->getClearToSendIds(i) == this->getAddress()) {
            inFrame = true;
            pos = i;
            break;
        }
    }

    int guard = 1;
    int propDelay = 3;
    if (inFrame) {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);

        // Wake up when its our turn to send data
        int timeSlot = pos * (propDelay + guard);
        scheduleAt(simTime() + timeSlot, this->eventSleepDataEnd);

        // Wake up at end of transmission phase
        scheduleAt(simTime() + (ctsCount * (propDelay + guard)), this->eventSleepTrxEnd);
    } else {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);

        // Wake up at end of transmission phase
        scheduleAt(simTime() + (ctsCount * (propDelay + guard)), this->eventSleepTrxEnd);
    }

    delete msg;
}

void RESSIoTNodeMac::sendRTS() {
    this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

    // Build RTS frame
    auto rtsPacket = new Packet("RTS");
    auto frame = makeShared<RESSIoTFrame>();
    frame->setPktKind(RESSIOT_RTS);
    frame->setReceiverAddress(this->satelliteAddr);
    frame->setTransmitterAddress(this->getAddress());
    frame->setChunkLength(B(par("headerLength").intValue()));

    // Set frame tags
    auto reqTag = rtsPacket->addTagIfAbsent<MacAddressReq>();
    reqTag->setDestAddress(this->satelliteAddr);
    reqTag->setSrcAddress(this->getAddress());

    auto protocolTag = rtsPacket->addTagIfAbsent<PacketProtocolTag>();
    protocolTag->setProtocol(&Protocol::apskPhy);

    rtsPacket->addTagIfAbsent<LoRaTag>();

    // Transmit packet
    rtsPacket->insertAtFront(frame);
    sendDown(rtsPacket);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT RTS FRAME");

    this->state = SLEEPING;
    int propDelay = 3;
    scheduleAt(simTime() + propDelay, this->eventSleep);
}

void RESSIoTNodeMac::sendData() {
    this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

    this->popTxQueue();

    // Update frame to use current satellite MAC address
    auto frame = currentTxFrame->removeAtFront<RESSIoTFrame>();
    frame->setReceiverAddress(this->satelliteAddr);
    currentTxFrame->insertAtFront(frame);

    sendDown(currentTxFrame);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT DATA FRAME");

    this->state = SLEEPING;
    int propDelay = 3;
    scheduleAt(simTime() + propDelay, this->eventSleep);
}

void RESSIoTNodeMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details)
{
    Enter_Method_Silent();
    if (signalID == IRadio::receptionStateChangedSignal)
    {
        IRadio::ReceptionState newRadioReceptionState = (IRadio::ReceptionState)value;
        if (receptionState == IRadio::RECEPTION_STATE_RECEIVING)
//            radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);

        receptionState = newRadioReceptionState;
//        handleWithFsm(mediumStateChange);
    }
    else if (signalID == LoRaRadio::droppedPacket)
    {
        //radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);
//        handleWithFsm(droppedPacket);
    }
    else if (signalID == IRadio::transmissionStateChangedSignal)
    {
        IRadio::TransmissionState newRadioTransmissionState = (IRadio::TransmissionState)value;
        if (transmissionState == IRadio::TRANSMISSION_STATE_TRANSMITTING && newRadioTransmissionState == IRadio::TRANSMISSION_STATE_IDLE)
        {
//            handleWithFsm(endTransmission);
//            radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);
        }
        transmissionState = newRadioTransmissionState;
    }
}

Packet *RESSIoTNodeMac::encapsulate(Packet *msg) {
    msg->setArrival(msg->getArrivalModuleId(), msg->getArrivalGateId());

    auto frame = makeShared<RESSIoTFrame>();
    frame->setChunkLength(B(headerLength));
    frame->setPktKind(RESSIOT_DATA);
    frame->setTransmitterAddress(address);
    frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);

    msg->insertAtFront(frame);

    return msg;
}

MacAddress RESSIoTNodeMac::getAddress() {
    return address;
}

}
