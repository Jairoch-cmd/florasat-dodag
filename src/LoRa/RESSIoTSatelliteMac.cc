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

            satIndex = par("satIndex");

            // lora parameters for beacon
            beaconSF = par("beaconSF");
            beaconTP = par("beaconTP");
            beaconCF = par("beaconCF");
            beaconBW = par("beaconBW");
            beaconCR = par("beaconCR");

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

            this->state = BROADCASTING;
            scheduleAt(simTime(), this->eventBroadcastBeacon);
        }
        else if (stage == INITSTAGE_LINK_LAYER) {
            radio->setRadioMode(IRadio::RADIO_MODE_TRANSCEIVER);
        }
    }

    void RESSIoTSatelliteMac::finish() {}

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
        switch (this->state) {
            case BROADCASTING:
                if (msg == this->eventBroadcastBeacon) {
                    this->sendBeacon();
                } else if (msg == this->eventBroadcastVCTS) {
                    this->sendVCTS();
                } else {
                    EV << "Unknown message received in state " << this->state << endl;
                }
                break;
            case LISTENING:
                if (msg == this->eventListenRTSEnd) {
                    this->state = BROADCASTING;
                    scheduleAt(simTime(), this->eventBroadcastVCTS);
                } else if (msg == this->eventListenDataEnd) {
                    this->state = BROADCASTING;
                    scheduleAt(simTime(), this->eventBroadcastBeacon);
                } else {
                    auto pkt = check_and_cast<Packet *>(msg);
                    pkt->popAtFront<LoRaPhyPreamble>();
                    const auto &frame = pkt->peekAtFront<RESSIoTFrame>();

                    switch (frame->getPktKind()) {
                        case RTS:
                            EV << "RECEIVED RTS from: " << frame->getTransmitterAddress() << endl;
                            this->rtsFrames.push_back(*frame);
                            break;
                        case DATAA:
                            EV << "RECEIVED DATA from: " << frame->getTransmitterAddress() << endl;
                            delete msg;
                            break;
                        default:
                            EV << "Unknown message received in state " << this->state << endl;
                    }
                }
                break;
        }
    }

    void RESSIoTSatelliteMac::handleUpperMessage(cMessage *msg) {}

    void RESSIoTSatelliteMac::handleLowerMessage(cMessage *msg) {
        auto pkt = check_and_cast<Packet *>(msg);
        pkt->popAtFront<LoRaPhyPreamble>();
        const auto &frame = pkt->peekAtFront<RESSIoTFrame>();

        if (frame->getReceiverAddress() != address) {
            delete msg;
            return;
        }

        scheduleAt(simTime(), msg);
    }

    void RESSIoTSatelliteMac::sendBeacon() {
        auto beacon = new Packet("Beacon");

        auto frame = makeShared<RESSIoTFrame>();
        frame->setPktKind(BEACONN);
        frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
        frame->setTransmitterAddress(this->getAddress());
        frame->setChunkLength(B(par("headerLength").intValue()));
        auto tag = beacon->addTagIfAbsent<MacAddressReq>();
        tag->setDestAddress(MacAddress::BROADCAST_ADDRESS);
        tag->setSrcAddress(this->getAddress());
        beacon->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);

        frame->setLoRaSF(beaconSF);
        frame->setLoRaTP(beaconTP);
        frame->setLoRaBW(inet::units::values::Hz(beaconBW));
        frame->setLoRaCF(inet::units::values::Hz(beaconCF));

        beacon->insertAtFront(frame);
        sendDown(beacon);
        if (hasGUI())
            getParentModule()->getParentModule()->bubble("SENT BEACON");

        this->state = LISTENING;
        int guard = 5;
        int wrx = 60;
        scheduleAt(simTime() + wrx + guard, this->eventListenRTSEnd);
    }

    void RESSIoTSatelliteMac::sendVCTS() {
        // Check count of RTS frames received
        if (this->rtsFrames.size() == 0) {
            this->state = BROADCASTING;
            scheduleAt(simTime(), this->eventBroadcastBeacon);
            return;
        }

        EV << "RTS frames received below:\n" << endl;
        for (auto frame : this->rtsFrames) {
            EV << frame << endl;
        }

        // Create and broadcast VCTS frame
        auto vctsPacket = new Packet("VCTS");

        auto frame = makeShared<RESSIoTFrame>();
        frame->setPktKind(VCTS);
        frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
        frame->setTransmitterAddress(this->getAddress());
        frame->setChunkLength(B(par("headerLength").intValue()));
        for (auto rtsFrame : this->rtsFrames) {
            frame->appendCTSAddresses(rtsFrame.getTransmitterAddress());
        }

        auto tag = vctsPacket->addTagIfAbsent<MacAddressReq>();
        tag->setDestAddress(MacAddress::BROADCAST_ADDRESS);
        tag->setSrcAddress(this->getAddress());
        vctsPacket->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);

        units::values::Hz loRaBW = inet::units::values::Hz(beaconBW);
        units::values::Hz loRaCF = inet::units::values::Hz(beaconCF);

        frame->setLoRaSF(beaconSF);
        frame->setLoRaTP(beaconTP);
        frame->setLoRaBW(loRaBW);
        frame->setLoRaCF(loRaCF);

        vctsPacket->insertAtFront(frame);
        sendDown(vctsPacket);
        if (hasGUI())
            getParentModule()->getParentModule()->bubble("VCTS FRAME SENT");

        this->rtsFrames.clear();

        this->state = LISTENING;
        int guard = 5;
        int drx = 60;
        scheduleAt(simTime() + drx + guard, this->eventListenDataEnd);
    }

    void RESSIoTSatelliteMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) {
        Enter_Method_Silent();
        if (signalID == IRadio::transmissionStateChangedSignal)
        {
            IRadio::TransmissionState newRadioTransmissionState = (IRadio::TransmissionState)value;

//            if (transmissionState == IRadio::TRANSMISSION_STATE_TRANSMITTING && newRadioTransmissionState == IRadio::TRANSMISSION_STATE_IDLE)
//                radio->setRadioMode(IRadio::RADIO_MODE_RECEIVER);

            transmissionState = newRadioTransmissionState;
        }

        if (simTime() >= getSimulation()->getWarmupPeriod())
        {
            signalName = getSignalName(signalID);
            if (strcmp(signalName, "LoRaGWRadioReceptionStarted")==0 && (int)value==satIndex)
                attemptedReceptionsPerSlot++;

            if (strcmp(signalName, "LoRaGWRadioReceptionFinishedCorrect")==0 && (int)value==satIndex)
                successfulReceptionsPerSlot++;

            if (strcmp(signalName, "belowSensitivityReception")==0 && (int)value==satIndex)
                belowSensitivityReceptions++;
        }
    }

    MacAddress RESSIoTSatelliteMac::getAddress() {
        return address;
    }
}
