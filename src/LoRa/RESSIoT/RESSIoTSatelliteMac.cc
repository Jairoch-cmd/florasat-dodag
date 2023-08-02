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

#include "inet/common/ModuleAccess.h"
#include "inet/common/ProtocolTag_m.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "LoRaPhy/LoRaPhyPreamble_m.h"
#include "LoRaApp/SimpleLoRaApp.h"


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
        drxTimesSignal = registerSignal("drxTimes");
        vctsSizesSignal = registerSignal("vctsSizes");

        outGate = findGate("upperMgmtOut");

        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        radio = check_and_cast<inet::physicallayer::IRadio *>(radioModule);

        // LoRa parameters for beacon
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

        double satelliteAltitude = 600.0 * 1000; // meters
        double propagationSpeed = 299792458.0; // Speed of light m/s
        double propagationDelay = satelliteAltitude / propagationSpeed;

        double propDelayGuard = par("propDelayGuard").doubleValue();

        double dataTransmissionDelay = this->computeTimeOnAir(par("dataPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->dataTimeSlot = dataTransmissionDelay + propagationDelay + propDelayGuard;

        double beaconTransmissionDelay = this->computeTimeOnAir(par("beaconPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->beaconTimeSlot = beaconTransmissionDelay + propagationDelay + propDelayGuard;

        double vctsTransmissionDelay = this->computeTimeOnAir(par("vctsPacketLenBits"), par("LoRaSF"), par("LoRaBW"), par("LoRaCR"));
        this->vctsTimeSlot = vctsTransmissionDelay + propagationDelay + propDelayGuard;

        this->state = BROADCASTING;
        scheduleAt(simTime(), this->eventBroadcastBeacon);
    }
    else if (stage == INITSTAGE_LINK_LAYER) {
        radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_TRANSCEIVER);
    }
}

void RESSIoTSatelliteMac::finish() {
    recordScalar("numBeaconPacketsSent", numBeaconPacketsSent);
    recordScalar("numVCTSPacketsSent", numVCTSPacketsSent);
    recordScalar("numDataPacketsReceived", numDataPacketsReceived);
    for (auto const& entry : this->numDataPacketsReceivedByNodeId) {
        std::string label = std::string("numDataPacketsReceivedByNodeId[") + std::to_string(entry.first) + std::string("]");
        recordScalar(label.c_str(), entry.second);
    }

    recordScalar("avgDataPacketsPerRound", (double) numDataPacketsReceived / numBeaconPacketsSent);

    recordScalar("dataPacketTime", this->dataTimeSlot);
    recordScalar("beaconPacketTime", this->beaconTimeSlot);
    recordScalar("vctsPacketTime", this->vctsTimeSlot);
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
    frame->setSrcId(this->getId());

    frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
    frame->setTransmitterAddress(this->getAddress());
    frame->setLoRaSF(LoRaSF);
    frame->setLoRaTP(LoRaTP);
    frame->setLoRaCR(LoRaCR);
    frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
    frame->setLoRaCF(inet::units::values::Hz(LoRaCF));

    frame->setChunkLength(b(par("beaconPacketLenBits").intValue()));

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
        emit(this->drxTimesSignal, 0.0);
        emit(this->vctsSizesSignal, 0);

        this->state = BROADCASTING;
        scheduleAt(simTime(), this->eventBroadcastBeacon);
        return;
    }

    emit(this->vctsSizesSignal, (int) this->rtsNodeIds.size());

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

    frame->setChunkLength(b(par("vctsPacketLenBits").intValue()));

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
    double guardedDrx = (this->rtsNodeIds.size() * this->dataTimeSlot) + par("drxGuard").doubleValue();

    emit(this->drxTimesSignal, guardedDrx);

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
}

MacAddress RESSIoTSatelliteMac::getAddress() {
    return address;
}

}
