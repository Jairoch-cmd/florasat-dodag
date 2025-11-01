#include <omnetpp.h>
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

#include <iostream>

#include "Ter_Dlk_kMac.h"
#include "Global/Messages/_20_Data_Link/kMacFrame_m.h"
#include "Global/Messages/_30_Network/Net_CstRoutingTag_m.h"
#include "Global/Messages/_30_Network/DDRARoutingHeader_m.h"
#include "Nodes/_10_Terminal/_40_Application/Ter_App.h"

using namespace routing::ddra;

namespace mac {

Define_Module(Ter_Dlk_kMac);

// Initialize the static global packet ID
int Ter_Dlk_kMac::globalPacketID = 0;

Ter_Dlk_kMac::~Ter_Dlk_kMac() {
    cancelAndDelete(eventTransmitData);
    cancelAndDelete(eventScheduleTransmission);
    cancelAndDelete(eventTransmitWindowEnd);
    cancelAndDelete(eventStartTransmission);
}

void Ter_Dlk_kMac::initialize(int stage) {
    MacProtocolBase::initialize(stage);
    
    if (stage == INITSTAGE_LOCAL) {
        cModule *radioModule = getModuleFromPar<cModule>(par("radioModule"), this);
        radioModule->subscribe(IRadio::transmissionStateChangedSignal, this);
        radio = check_and_cast<IRadio *>(radioModule);

        // Debug output parameter
        debugOutput = false;

        // LoRa parameters
        LoRaSF = par("LoRaSF");
        LoRaTP = par("LoRaTP");
        LoRaCF = par("LoRaCF");
        LoRaBW = par("LoRaBW");
        LoRaCR = par("LoRaCR");

        // Mac parameters
        ttwDuration = par("ttwDuration");
        ttwIdle = par("ttwIdle");
        ttxStart_min = par("ttxStart_min");
        ttxStart_max = par("ttxStart_max");
        ttxIdle_min = par("ttxIdle_min");
        ttxIdle_max = par("ttxIdle_max");

        Ntw = par("Ntw");
        Ntx = par("Ntx");

        currentTwCount = 0;
        currentTxCount = 0;
        ttxStart = 0;
        ttxIdle = 0;
        
        // Initialize counters for statistics
        numTransmissions = 0; // Counter for repetitions sent
        numTransmissionWindows = 0; // Counter for messages sent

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

void Ter_Dlk_kMac::finish() {
    recordScalar("transmittedRepetitions", this->numTransmissions);
    recordScalar("transmittedMessages", this->numTransmissionWindows); // Record unique messages sent
}

void Ter_Dlk_kMac::configureNetworkInterface() {
    networkInterface->setMacAddress(address);
    networkInterface->setMtu(par("mtu"));
    networkInterface->setMulticast(true);
    networkInterface->setBroadcast(true);
    networkInterface->setPointToPoint(false);
}

void Ter_Dlk_kMac::handleSelfMessage(cMessage *msg) {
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

void Ter_Dlk_kMac::scheduleTransmission() {
    if (this->txQueue->getNumPackets() > 0) {
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": starting transmission phase with " << Ntw << " windows" << endl;
        }
        this->currentState = KIWAN_TRANSMIT;
        currentTwCount = 0;
        
        // Schedule the first transmission window
        EV << "before first scheduleAt"<<endl;
        scheduleAt(simTime(), this->eventStartTransmission);
    } else {
        // No data to send, remain idle
        this->currentState = KIWAN_IDLE;
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": has no data to send, waiting for new data" << endl;
        }
    }
}

void Ter_Dlk_kMac::startTransmissionWindow() {
    if (currentTwCount < Ntw) {
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": starting transmission window #" << (currentTwCount + 1) << " of " << Ntw << endl;
        }
        
        // Reset transmission counter for this window
        currentTxCount = 0;
        
        // Get the packet to transmit from the queue only for the first transmission window
        if (currentTwCount == 0) {
            if (this->txQueue->getNumPackets() > 0) {
                this->popTxQueue();
                // Increment the count of unique packets (first window of a transmission sequence)
                numTransmissionWindows++;

            } else {
                // No packets to transmit, end the transmission window early
                if (debugOutput) {
                    std::cout << "Node " << address << " at time " << simTime() << ": has no packets in queue, ending transmission window" << endl;
                }
                currentState = KIWAN_IDLE;
                scheduleAt(simTime() + ttwIdle, this->eventScheduleTransmission);
                return;
            }
        } else if (!currentTxFrame) {
            // If somehow we don't have a frame for subsequent windows
            if (debugOutput) {
                std::cout << "Node " << address << " at time " << simTime() << ": has no current frame for window #" << (currentTwCount + 1) << ", ending transmission" << endl;
            }
            currentState = KIWAN_IDLE;
            scheduleAt(simTime() + ttwIdle, this->eventScheduleTransmission);
            return;
        }
        
        // Schedule the first transmission after ttxStart delay randomly within ttxStart_min and ttxStart_max
        ttxStart = uniform(ttxStart_min, ttxStart_max);
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": scheduling first transmission in window #" << (currentTwCount + 1) << " after " << ttxStart << " seconds" << endl;
        }

        scheduleAt(simTime() + ttxStart, this->eventTransmitData);
        
        // Schedule end of this transmission window
        scheduleAt(simTime() + ttwDuration, this->eventTransmitWindowEnd);
        
        currentTwCount++;
    } else {
        // All transmission windows completed
        currentState = KIWAN_IDLE;
        scheduleAt(simTime() + ttwIdle, this->eventScheduleTransmission);
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": completed all transmission windows, returning to IDLE" << endl;
        }
    }
}

void Ter_Dlk_kMac::handleTransmitWindowEnd() {
    if (debugOutput) {
        std::cout << "Node " << address << " at time " << simTime() << ": transmission window #" << currentTwCount << " completed" << endl;
    }
    
    // Schedule the next transmission window after ttwIdle delay
    if (currentTwCount < Ntw) {
        scheduleAt(simTime() + ttwIdle, this->eventStartTransmission);
    } else {
        // All transmission windows completed - delete the frame only after all windows
        this->deleteCurrentTxFrame();
        
        // Check if more data is waiting
        checkForWaitingData();
    }
}

void Ter_Dlk_kMac::checkForWaitingData() {
    if (this->txQueue->getNumPackets() > 0) {
        // More data waiting, start a new transmission procedure
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": has more data waiting after transmission, starting new procedure" << endl;
        }
        currentTwCount = 0;
        scheduleAt(simTime(), this->eventStartTransmission);
    } else {
        // No more data, go to idle
        currentState = KIWAN_IDLE;
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": has no more data, returning to IDLE" << endl;
        }
        // Don't schedule periodic check, wait for data arrival
    }
}

void Ter_Dlk_kMac::sendData() {
    if (currentTxCount < Ntx) {
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": sending transmission #" << (currentTxCount + 1) 
                    << " in window #" << currentTwCount << endl;
        }
        
        this->radio->setRadioMode(IRadio::RADIO_MODE_TRANSMITTER);

        // Create a duplicate of the current frame for transmission
        auto frameCopy = currentTxFrame->dup();

        // Set some parameters
        auto oldFrameChunk = frameCopy->popAtFront<KiWanFrame>();
        auto newFrame = makeShared<KiWanFrame>(*oldFrameChunk);
        int repetitionNumber = ((currentTwCount - 1) * Ntx) + (currentTxCount + 1);
        newFrame->setRepetition(repetitionNumber);
        newFrame->setSentAt(simTime().dbl());
        frameCopy->insertAtFront(newFrame);

        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime()
                      << ": sending frame with ID: " << newFrame->getId() << endl;
        }

        EV << "Ter_Dlk_kMac::sendData" <<endl;

        if(repetitionNumber > 1){
            auto *loRaApp = check_and_cast<Ter_App *>(getParentModule()->getParentModule()->getSubmodule("SimpleLoRaApp"));

            std::pair<int, int> satPair;
            std::pair<int, int> gsDevPair;
            std::pair<std::pair<int, int>, std::pair<int, int>> new_route= loRaApp->recalculateRoute();
            satPair = new_route.first;
            gsDevPair = new_route.second;

            EV << "satPair: " << satPair.first << ";"<< satPair.second <<endl;
            EV << "gsDevPair: " << gsDevPair.first << ";"<< gsDevPair.second <<endl;


            frameCopy->removeAtFront<KiWanFrame>();
            const auto& routingHeaderChunk = frameCopy->peekAtFront<DDRARoutingHeader>();
            frameCopy->removeAtFront<DDRARoutingHeader>();
            auto newFrameRouting = makeShared<DDRARoutingHeader>(*routingHeaderChunk);
            newFrameRouting->setSrcGs(gsDevPair.first);
            newFrameRouting->setSrcSat(satPair.first);
            newFrameRouting->setDstSat(satPair.second);
            newFrameRouting->setDstGs(gsDevPair.second);
            frameCopy->insertAtFront(newFrameRouting);
            frameCopy->insertAtFront(newFrame);


            auto tag = frameCopy->getTagForUpdate<routing::CstRoutingTag>();
            tag->setSrcGs(gsDevPair.first);
            tag->setSrcSat(satPair.first);
            tag->setDstSat(satPair.second);
            tag->setDstGs(gsDevPair.second);
            tag->setSrcId(gsDevPair.first);
            tag->setDstId(gsDevPair.second);
        }


        //EV << "Headers: "<<endl;
        //newFrame->printToStream(EV, cLog::logLevel, 0);
        //EV << "\nFIN headers: "<< endl;
        EV << "newFrame->getRepetition(): " << newFrame->getRepetition() <<endl;
        EV << "newFrame->getId(): " << newFrame->getId()<< endl;


        auto sequence   = dynamicPtrCast<const SequenceChunk>(frameCopy->peekData());
        int index = 0;
        for (const auto& chunk : sequence->getChunks()) {
            EV << "Chunk #" << index << ": " << chunk->getChunkType()
                    << " - length: " << chunk->getChunkLength() << endl;
            chunk->printToStream(EV, cLog::logLevel, 0);
            EV << "\n -"<<endl;
            index = index +1;
        }
        EV << "-------"<<endl;

        sendDown(frameCopy);

        // if (hasGUI()) getParentModule()->getParentModule()->bubble("SENT DATA FRAME");

        this->numTransmissions++;
        
        // Increment transmission counter
        currentTxCount++;
        
        // Schedule next transmission if not at limit
        if (currentTxCount < Ntx) {
            // Schedule next transmission after ttxIdle delay randomly
            ttxIdle = uniform(ttxIdle_min, ttxIdle_max);
            if (debugOutput) {
                std::cout << "Node " << address << " at time " << simTime() << ": scheduling next transmission in window #" << currentTwCount 
                        << " after " << ttxIdle << " seconds" << endl;
            }
            scheduleAt(simTime() + ttxIdle, this->eventTransmitData);
        }
    }
}

void Ter_Dlk_kMac::handleUpperMessage(cMessage *msg) {
    auto pkt = check_and_cast<Packet *>(msg);
    pkt->addTagIfAbsent<PacketProtocolTag>()->setProtocol(&Protocol::apskPhy);
    auto pktEncap = encapsulate(pkt);

    this->txQueue->enqueuePacket(pktEncap);
    
    // If idle, start transmission procedure immediately
    if (currentState == KIWAN_IDLE) {
        if (debugOutput) {
            std::cout << "Node " << address << " at time " << simTime() << ": received data while idle, starting transmission immediately" << endl;
        }
        scheduleTransmission();
    }
}

void Ter_Dlk_kMac::handleLowerMessage(cMessage *msg) {
    // for the moment, no messages from satellite
}

Packet *Ter_Dlk_kMac::encapsulate(Packet *msg) {
    auto frame = makeShared<KiWanFrame>();
    frame->setKind(UL_DATA);
    frame->setId(globalPacketID); // Use the shared global packet ID
    frame->setReceiverAddress(MacAddress::BROADCAST_ADDRESS);
    frame->setTransmitterAddress(this->getAddress());
    frame->setLoRaSF(LoRaSF);
    frame->setLoRaTP(LoRaTP);
    frame->setLoRaCR(LoRaCR);
    frame->setLoRaBW(inet::units::values::Hz(LoRaBW));
    frame->setLoRaCF(inet::units::values::Hz(LoRaCF));
    frame->setSrcId(this->getId());

    frame->setQueuedAt(simTime().dbl());

    frame->setChunkLength(b(128));    
    msg->insertAtFront(frame);

    globalPacketID++; // Increment the global packet ID
    return msg;
}

void Ter_Dlk_kMac::receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details)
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

MacAddress Ter_Dlk_kMac::getAddress() {
    return address;
}

} // namespace mac
