#include "KiWanSatelliteMac.h"
#include "KiWanFrame_m.h"
#include "inet/common/ModuleAccess.h"
#include "inet/common/ProtocolTag_m.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "LoRaPhy/LoRaPhyPreamble_m.h"
#include "LoRaApp/SimpleLoRaApp.h"

namespace flora {

Define_Module(KiWanSatelliteMac);

KiWanSatelliteMac::~KiWanSatelliteMac() {
    cancelAndDelete(eventStartListening);
}

void KiWanSatelliteMac::initialize(int stage) {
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
            address = MacAddress::generateAutoAddress(); // assign automatic address
            par("address").setStringValue(address.str().c_str()); // change module parameter from "auto" to concrete address
        }
        else {
            address.setAddress(addressString);
        }

        scheduleAt(simTime(), this->eventStartListening);
    }
    else if (stage == INITSTAGE_LINK_LAYER) {
        radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_TRANSCEIVER);
    }
}

void KiWanSatelliteMac::finish() {
    recordScalar("packetsProcessed", numProcessed);
    recordScalar("collisionsDetected", numCollisions);
}

void KiWanSatelliteMac::configureNetworkInterface() {
    networkInterface->setMtu(par("mtu"));
    networkInterface->setMulticast(false);
    networkInterface->setBroadcast(true);
    networkInterface->setPointToPoint(false);
}

void KiWanSatelliteMac::handleSelfMessage(cMessage *msg) {
    switch (currentState) {
        case KIWAN_LISTEN:
            handleListenState(msg);
            break;
        case KIWAN_RESPOND:
            handleResponseState(msg);
            break;
    }
}

void KiWanSatelliteMac::handleListenState(cMessage *msg) {
    // Just set the radio to receiver mode once
    if (msg == this->eventStartListening) {
        radio->setRadioMode(inet::physicallayer::IRadio::RADIO_MODE_RECEIVER);
        // No need to reschedule - the MAC will now passively listen
        EV_INFO << "KiWanSatelliteMac switched to LISTEN state" << endl;
    }
}


void KiWanSatelliteMac::handleResponseState(cMessage *msg) {
    currentState = KIWAN_LISTEN;
}



void KiWanSatelliteMac::handleUpperMessage(cMessage *msg) {
    delete msg;
}

// Implement KiWAN protocol procedures according to specification
void KiWanSatelliteMac::handleLowerMessage(cMessage *msg) {
    auto packet = check_and_cast<Packet *>(msg);
    packet->popAtFront<LoRaPhyPreamble>();
    const auto& frame = packet->peekAtFront<KiWanFrame>();

    if (frame->getKind() == UL_DATA) {
        numProcessed++;
        EV_INFO << "KiWanSatelliteMac received UL_DATA message #" << numProcessed << endl;
    }
    
    // Always delete the message after processing
    delete msg;
}

MacAddress KiWanSatelliteMac::getAddress() {
    return address;
}

void KiWanSatelliteMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) {
    Enter_Method_Silent();

    const char *signalName = getSignalName(signalID);
    if (strcmp(signalName, "LoRaGWRadioReceptionFinishedIgnoring") == 0 && (int) value == par("satIndex").intValue()) {
        numCollisions++;    
        }
}

} // namespace flora
