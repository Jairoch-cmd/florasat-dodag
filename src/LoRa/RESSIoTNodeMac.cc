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
        // subscribe for the information of the carrier sense
        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        radioModule->subscribe(IRadio::transmissionStateChangedSignal, this);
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

        this->propDelayRTS = this->computePropagationDelay(900, 10);
        this->propDelayData = this->computePropagationDelay(900, 10);

        this->state = LISTENING;
        scheduleAt(simTime(), this->eventListenBeacon);
    } else if (stage == INITSTAGE_LINK_LAYER) {
        this->radio->setRadioMode(IRadio::RADIO_MODE_RECEIVER);
    }
}

void RESSIoTNodeMac::finish() {}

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

    // Select time slot and wake up at time slot to send RTS

    double maxBackOff = par("wrx").doubleValue();
    // alpha : {0.4 -> 19, 0.5 -> 26, 0.55 -> 26, 0.6 -> 27, 0.65 -> 26, 0.7 -> 27, 0.75 -> 27, 0.8 -> 20}
    double mediaExp = 0.6;
    double iaTime = exponential(maxBackOff * mediaExp);
    iaTime = min(iaTime, maxBackOff);
    iaTime = maxBackOff - iaTime;
    double fraction_RTS = 0.1;
    double slotTime = (this->propDelayRTS * 1.5) * fraction_RTS;
    // backOffTime
    double timeSlot = slotTime * round(iaTime / slotTime);
    EV << "time slot: " << timeSlot << endl;

    // The guarded time is defined by the Wrx period minus the time it takes for a node to send an RTS frame to the satellite
    // which would be the propagation delay plus the guard time to account for variable distances
//    int guardedWrx = par("wrx").intValue() - (par("propagationDelay").intValue() + par("propagationDelayGuard").intValue());
//    int timeSlot = uniform(0, guardedWrx);

    scheduleAt(simTime() + timeSlot, this->eventSleepRTSEnd);

    EV << "slot time: " << slotTime << endl;
    // Wake up at end of Wrx time period
    scheduleAt(simTime() + par("wrx") + 1, this->eventSleepWrxEnd);
}

void RESSIoTNodeMac::receiveBeacon(cMessage *msg) {
    this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("RECEIVED BEACON FRAME");

    const auto &frame = check_and_cast<Packet *>(msg)->peekAtFront<RESSIoTFrame>();
    this->satelliteAddr = frame->getTransmitterAddress();

    if (this->txQueue->isEmpty()) {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);
        scheduleAt(simTime() + par("wrx") + 1, this->eventSleepWrxEnd);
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

    int guardedPropDelayData = this->propDelayData * 1.2;
    if (inFrame) {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);

        // Wake up when its our turn to send data
        double timeSlot = pos * guardedPropDelayData;
        scheduleAt(simTime() + timeSlot, this->eventSleepDataEnd);

        // Wake up at end of transmission phase
        double drx = ctsCount * guardedPropDelayData;
        scheduleAt(simTime() + drx, this->eventSleepDrxEnd);
    } else {
        this->state = SLEEPING;
        scheduleAt(simTime(), this->eventSleep);

        // Wake up at end of transmission phase
        double drx = ctsCount * guardedPropDelayData;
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

    frame->setChunkLength(B(par("headerLength").intValue()));

    // Set frame tags
    auto protocolTag = rtsPacket->addTagIfAbsent<PacketProtocolTag>();
    protocolTag->setProtocol(&Protocol::apskPhy);

    rtsPacket->addTagIfAbsent<LoRaTag>();

    // Transmit packet
    rtsPacket->insertAtFront(frame);

    sendDown(rtsPacket);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT RTS FRAME");
}

void RESSIoTNodeMac::sendData() {
    this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

    currentTxFrame = nullptr;
    this->popTxQueue();

    // Update frame to use current satellite MAC address
    auto frame = currentTxFrame->removeAtFront<RESSIoTFrame>();
    frame->setReceiverAddress(this->satelliteAddr);
    currentTxFrame->insertAtFront(frame);

    sendDown(currentTxFrame);

    if (hasGUI())
        getParentModule()->getParentModule()->bubble("SENT DATA FRAME");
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
    frame->setTransmitterAddress(address);

    frame->setChunkLength(B(par("headerLength").intValue()));

    msg->insertAtFront(frame);

    return msg;
}

double RESSIoTNodeMac::computePropagationDelay(double packetLenBits, int SF) {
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

MacAddress RESSIoTNodeMac::getAddress() {
    return address;
}

}
