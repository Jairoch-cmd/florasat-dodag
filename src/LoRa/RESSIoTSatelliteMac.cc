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

            waitingForDC = false;
            dutyCycleTimer = new cMessage("Duty Cycle Timer");
            beaconPeriod = new cMessage("Beacon Timer");
            endTXslot = new cMessage("UplinkSlot_End");
            beaconGuardStart = new cMessage("Beacon_Guard_Start");
            beaconReservedEnd = new cMessage("Beacon_Reserved_End");

            // beacon parameters
            beaconStart = par("beaconStart");
            beaconPeriodTime = par("beaconPeriodTime");
            beaconReservedTime = par("beaconReservedTime");
            beaconGuardTime = par("beaconGuardTime");

            pingNumber = par("pingNumber");
            satIndex = par("satIndex");

            // class S parameters
            maxToA = par("maxToA");
            clockThreshold = par("clockThreshold");
            classSslotTime = 2*clockThreshold + maxToA;
            //maxClassSslots = floor((beaconPeriodTime - beaconGuardTime - beaconReservedTime) / classSslotTime);

            // lora parameters for beacon
            beaconSF = par("beaconSF");
            beaconTP = par("beaconTP");
            beaconCF = par("beaconCF");
            beaconBW = par("beaconBW");
            beaconCR = par("beaconCR");

            classSslotStatus.setName("ClassS_Slot_Status");
            classSslotBeacon.setName("ClassS_Slot_Beacon_Number");
            classSslotReceptionAttempts.setName("ClassS_Reception_Attempts_Per_Slot");
            classSslotReceptionSuccess.setName("ClassS_Successful_Receptions_Per_Slot");
            classSslotReceptionBelowSensitivity.setName("ClassS_BelowSensitivity_Receptions_Per_Slot");

            // schedule beacon when using class B or S
    //        const char *usedClass = par("classUsed");
    //        if (strcmp(usedClass,"A"))
    //        {
    //            scheduleAt(simTime() + beaconStart, beaconPeriod);
    //            isClassA = false;
    //
    //            if (!strcmp(usedClass,"B"))
    //                isClassB = true;
    //
    //            if (!strcmp(usedClass,"S"))
    //                isClassS = true;
    //        }

            const char *addressString = par("address");
            GW_forwardedDown = 0;
            GW_droppedDC = 0;
            if (!strcmp(addressString, "auto"))
            {
                // assign automatic address
                address = MacAddress::generateAutoAddress();
                // change module parameter from "auto" to concrete address
                par("address").setStringValue(address.str().c_str());
            }
            else
                address.setAddress(addressString);

            this->state = BROADCASTING_BEACON;
            scheduleAt(simTime(), new cMessage());
        }
        else if (stage == INITSTAGE_LINK_LAYER) {
            radio->setRadioMode(IRadio::RADIO_MODE_TRANSCEIVER);
        }
    }

    void RESSIoTSatelliteMac::finish() {
        recordScalar("GW_forwardedDown", GW_forwardedDown);
        recordScalar("GW_droppedDC", GW_droppedDC);
        cancelAndDelete(dutyCycleTimer);
        cancelAndDelete(beaconPeriod);
        cancelAndDelete(endTXslot);
        cancelAndDelete(beaconGuardStart);
        cancelAndDelete(beaconReservedEnd);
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
        switch (this->state) {
            case BROADCASTING_BEACON:
                EV << "broadcasting state" << endl;
                this->sendBeacon();
                break;
            case LISTENING_RTS:
                EV << "listening rts state" << endl;
                this->listeningRTS();
                break;
            case BROADCASTING_VCTS:
                EV << "broadcasting vcts state" << endl;
                this->sendVCTS();
                break;
            case LISTENING:
                EV << "listening state" << endl;
                this->listenData();
                break;
        }
    }

    void RESSIoTSatelliteMac::handleUpperMessage(cMessage *msg) {
        // In sim packet will never come from app layer in satellite so this code will never run
        // TODO complete implementation of lorawan class B in GW
        if (!waitingForDC) {
            auto pkt = check_and_cast<Packet *>(msg);
            const auto &frame = pkt->peekAtFront<LoRaMacFrame>();
            if (pkt->getControlInfo())
                delete pkt->removeControlInfo();

            auto tag = pkt->addTagIfAbsent<MacAddressReq>();

            tag->setDestAddress(frame->getReceiverAddress());

            // TODO check where these values come from
            waitingForDC = true;
            double delta;
            if(frame->getLoRaSF() == 7) delta = 0.61696;
            if(frame->getLoRaSF() == 8) delta = 1.23392;
            if(frame->getLoRaSF() == 9) delta = 2.14016;
            if(frame->getLoRaSF() == 10) delta = 4.28032;
            if(frame->getLoRaSF() == 11) delta = 7.24992;
            if(frame->getLoRaSF() == 12) delta = 14.49984;
            scheduleAt(simTime() + delta, dutyCycleTimer);
            GW_forwardedDown++;
            pkt->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);

            sendDown(pkt);
        }
        else {
            GW_droppedDC++;
            delete msg;
        }
    }

    void RESSIoTSatelliteMac::handleLowerMessage(cMessage *msg) {
        auto pkt = check_and_cast<Packet *>(msg);
        auto header = pkt->popAtFront<LoRaPhyPreamble>();
        const auto &frame = pkt->peekAtFront<RESSIoTFrame>();

        if (frame->getPktKind() == RTS) {
            EV << "RECEIVED RTS from: " << frame->getTransmitterAddress() << endl;
            rtsFrames.push_back(*frame);
        }

        if (frame->getPktKind() == DATAA) {
            EV << "RECEIVED DATA from: " << frame->getTransmitterAddress() << endl;
            delete msg;
        }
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

        units::values::Hz loRaBW = inet::units::values::Hz(beaconBW);
        units::values::Hz loRaCF = inet::units::values::Hz(beaconCF);

        frame->setLoRaSF(beaconSF);
        frame->setLoRaTP(beaconTP);
        frame->setLoRaBW(loRaBW);
        frame->setLoRaCF(loRaCF);

        beacon->insertAtFront(frame);
        sendDown(beacon);
        if (hasGUI())
            getParentModule()->getParentModule()->bubble(beaconSentText);

        this->state = LISTENING_RTS;
        scheduleAt(simTime(), new cMessage());
    }

    void RESSIoTSatelliteMac::listeningRTS() {
        this->state = BROADCASTING_VCTS;

        int guard = 5;
        int wrx = 60;
        scheduleAt(simTime() + wrx + guard, new cMessage());
    }

    void RESSIoTSatelliteMac::sendVCTS() {
        // Check count of RTS frames received
        if (this->rtsFrames.size() == 0) {
            this->state = BROADCASTING_BEACON;
            scheduleAt(simTime(), new cMessage());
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
        scheduleAt(simTime(), new cMessage());
    }

    void RESSIoTSatelliteMac::listenData() {
        this->state = BROADCASTING_BEACON;

        int guard = 5;
        int drx = 60;
        scheduleAt(simTime() + drx + guard, new cMessage());
    }

    MacAddress RESSIoTSatelliteMac::getAddress() {
        return address;
    }

    void RESSIoTSatelliteMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) {
        Enter_Method_Silent();
        if (signalID == IRadio::transmissionStateChangedSignal)
        {
            IRadio::TransmissionState newRadioTransmissionState = (IRadio::TransmissionState)value;

            if (transmissionState == IRadio::TRANSMISSION_STATE_TRANSMITTING && newRadioTransmissionState == IRadio::TRANSMISSION_STATE_IDLE)
                radio->setRadioMode(IRadio::RADIO_MODE_RECEIVER);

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
}
