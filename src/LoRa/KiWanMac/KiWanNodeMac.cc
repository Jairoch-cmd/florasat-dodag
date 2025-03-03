#include <omnetpp.h>
#include "KiWanNodeMac.h"
#include "KiWanFrame_m.h"
#include "inet/common/packet/Packet.h"
#include "inet/common/ModuleAccess.h"
#include "inet/common/INETDefs.h"
#include "inet/linklayer/common/MacAddressTag_m.h"
#include "inet/common/ProtocolTag_m.h"
#include "inet/common/Units.h"
#include "inet/common/packet/chunk/BytesChunk.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/common/MacAddress_m.h"
#include "inet/physicallayer/wireless/common/base/packetlevel/PhysicalLayerDefs.h"

namespace flora {

Define_Module(KiWanNodeMac);

KiWanNodeMac::~KiWanNodeMac() {
    cancelAndDelete(eventTransmitData);
    cancelAndDelete(eventScheduleTransmission);
    cancelAndDelete(eventTransmitWindowEnd);
    cancelAndDelete(eventStartTransmission);
}

void KiWanNodeMac::initialize(int stage) {
    MacProtocolBase::initialize(stage);
    
    if (stage == INITSTAGE_LOCAL) {
        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        radioModule->subscribe(IRadio::transmissionStateChangedSignal, this);
        radio = check_and_cast<IRadio *>(radioModule);

        // LoRa parameters
        LoRaSF = par("LoRaSF");
        LoRaTP = par("LoRaTP");
        LoRaCF = par("LoRaCF");
        LoRaBW = par("LoRaBW");
        LoRaCR = par("LoRaCR");

        // Mac parameters
        ttwDuration = par("ttwDuration");
        ttwIdle = par("ttwIdle");
        ttxStart = par("ttxStart");
        ttxIdle = par("ttxIdle");

        Ntw = par("Ntw");
        Ntx = par("Ntx");

        currentTwCount = par("currentTwCount");
        currentTxCount = par("currentTxCount");

        const char *addressString = par("address");
        if (!strcmp(addressString, "auto")) {
            address = MacAddress::generateAutoAddress(); // assign automatic address
            par("address").setStringValue(address.str().c_str()); // change module parameter from "auto" to concrete address
        }
        else {
            address.setAddress(addressString);
        }

        txQueue = check_and_cast<queueing::IPacketQueue *>(getSubmodule("queue"));
        
        currentState = KIWAN_IDLE;
    }
    else if (stage == INITSTAGE_LINK_LAYER) {
        this->radio->setRadioMode(IRadio::RADIO_MODE_SLEEP);
    }
}

void KiWanNodeMac::finish() {
    recordScalar("numTransmissions", this->numTransmissions);
}

void KiWanNodeMac::configureNetworkInterface() {
    networkInterface->setMacAddress(address);
    networkInterface->setMtu(par("mtu"));
    networkInterface->setMulticast(true);
    networkInterface->setBroadcast(true);
    networkInterface->setPointToPoint(false);
}

void KiWanNodeMac::handleSelfMessage(cMessage *msg) {
    switch(currentState) {
        case KIWAN_IDLE:
            if (msg == this->eventScheduleTransmission) {
                scheduleTransmission();
            }
            break;
            
        case KIWAN_TRANSMIT:
            if (msg == this->eventStartTransmission) {
                startTransmissionWindow();
            }
            else if (msg == this->eventTransmitData) {
                sendData();
            }
            else if (msg == this->eventTransmitWindowEnd) {
                handleTransmitWindowEnd();
            }
            break;
    }
}

void KiWanNodeMac::scheduleTransmission() {
    if (this->txQueue->getNumPackets() > 0) {
        EV_INFO << "Node " << address << " starting transmission phase with " << Ntw << " windows" << endl;
        this->currentState = KIWAN_TRANSMIT;
        currentTwCount = 0;
        
        // Schedule the first transmission window
        scheduleAt(simTime(), this->eventStartTransmission);
    } else {
        // No data to send, remain idle
        this->currentState = KIWAN_IDLE;
        EV_INFO << "Node " << address << " has no data to send, waiting for new data" << endl;
    }
}

void KiWanNodeMac::startTransmissionWindow() {
    if (currentTwCount < Ntw) {
        EV_INFO << "Node " << address << " starting transmission window #" << (currentTwCount + 1) << " of " << Ntw << endl;
        
        // Reset transmission counter for this window
        currentTxCount = 0;
        
        // Get the packet to transmit from the queue at the start of the window
        if (this->txQueue->getNumPackets() > 0) {
            this->popTxQueue();
        } else {
            // No packets to transmit, end the transmission window early
            EV_INFO << "Node " << address << " has no packets in queue, ending transmission window" << endl;
            currentState = KIWAN_IDLE;
            scheduleAt(simTime() + ttwIdle, this->eventScheduleTransmission);
            return;
        }
        
        // Schedule the first transmission after ttxStart delay
        scheduleAt(simTime() + ttxStart, this->eventTransmitData);
        
        // Schedule end of this transmission window
        scheduleAt(simTime() + ttwDuration, this->eventTransmitWindowEnd);
        
        currentTwCount++;
    } else {
        // All transmission windows completed
        currentState = KIWAN_IDLE;
        scheduleAt(simTime() + ttwIdle, this->eventScheduleTransmission);
        EV_INFO << "Node " << address << " completed all transmission windows, returning to IDLE" << endl;
    }
}

void KiWanNodeMac::handleTransmitWindowEnd() {
    EV_INFO << "Node " << address << " transmission window #" << currentTwCount << " completed" << endl;
    
    // Delete the current transmission frame as we're done with this window
    this->deleteCurrentTxFrame();
    
    // Schedule the next transmission window after ttwIdle delay
    if (currentTwCount < Ntw) {
        scheduleAt(simTime() + ttwIdle, this->eventStartTransmission);
    } else {
        // All transmission windows completed - check if more data is waiting
        checkForWaitingData();
    }
}

void KiWanNodeMac::checkForWaitingData() {
    if (this->txQueue->getNumPackets() > 0) {
        // More data waiting, start a new transmission procedure
        EV_INFO << "Node " << address << " has more data waiting after transmission, starting new procedure" << endl;
        currentTwCount = 0;
        scheduleAt(simTime(), this->eventStartTransmission);
    } else {
        // No more data, go to idle
        currentState = KIWAN_IDLE;
        EV_INFO << "Node " << address << " has no more data, returning to IDLE" << endl;
        // Don't schedule periodic check, wait for data arrival
    }
}

void KiWanNodeMac::sendData() {
    if (currentTxCount < Ntx) {
        EV_INFO << "Node " << address << " sending transmission #" << (currentTxCount + 1) 
                << " in window #" << currentTwCount << endl;
        
        this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

        // Create a duplicate of the current frame for transmission
        auto frameCopy = currentTxFrame->dup();
        sendDown(frameCopy);

        if (hasGUI()) getParentModule()->getParentModule()->bubble("SENT DATA FRAME");

        this->numTransmissions++;
        
        // Increment transmission counter
        currentTxCount++;
        
        // Schedule next transmission if not at limit
        if (currentTxCount < Ntx) {
            scheduleAt(simTime() + ttxIdle, this->eventTransmitData);
        }
    }
}

void KiWanNodeMac::handleUpperMessage(cMessage *msg) {
    auto pkt = check_and_cast<Packet *>(msg);
    pkt->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);
    auto pktEncap = encapsulate(pkt);

    this->txQueue->enqueuePacket(pktEncap);
    
    // If idle, start transmission procedure immediately
    if (currentState == KIWAN_IDLE) {
        EV_INFO << "Node " << address << " received data while idle, starting transmission immediately" << endl;
        scheduleTransmission();
    }
}

void KiWanNodeMac::handleLowerMessage(cMessage *msg) {
    // for the moment, no messages from satellite
}

Packet *KiWanNodeMac::encapsulate(Packet *msg) {
    auto frame = makeShared<KiWanFrame>();
    frame->setKind(UL_DATA);
    frame->setId(this->packetID);
    frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
    frame->setTransmitterAddress(this->getAddress());
    frame->setLoRaSF(LoRaSF);
    frame->setLoRaTP(LoRaTP);
    frame->setLoRaCR(LoRaCR);
    frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
    frame->setLoRaCF(inet::units::values::Hz(LoRaCF));

    frame->setChunkLength(b(128));    
    msg->insertAtFront(frame);

    this->packetID++;
    return msg;
}

void KiWanNodeMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details)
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

MacAddress KiWanNodeMac::getAddress() {
    return address;
}

} // namespace flora
