/*
 * PacketHandlerRouting.cc
 *
 *  Created on: Feb 08, 2022
 *      Author: Robin Ohs
 */

#include "ISLInterface.h"

#include "inet/common/packet/printer/PacketPrinter.h"

namespace flora {
namespace satellite {

Define_Module(ISLInterface);

void ISLInterface::initialize(int stage) {
    ClockUserModuleMixin::initialize(stage);
    if (stage == inet::INITSTAGE_LOCAL) {
        collectionTimer = new ClockEvent("CollectionTimer");
        islOutGate = gate("islOut");
        sender = check_and_cast<PacketHandlerRouting *>(getParentModule()->getParentModule()->getSubmodule("packetHandler"));
    }
}

void ISLInterface::handleMessage(cMessage *msg) {
    // events
    if (msg == collectionTimer) {
        collectPacket();
    }
}

void ISLInterface::collectPacket() {
    cGate *gate = inputGate->getPathStartGate();
    if (!provider->canPullSomePacket(gate)) {
        return;
    }

    cChannel *channel = islOutGate->findTransmissionChannel();
    if (channel == nullptr) {
        Packet *pkt = provider->pullPacket(gate);
        take(pkt);

        handlePacketProcessed(pkt);
        numDroppedPackets++;
        sender->dropPacket(pkt, PacketDropReason::INTERFACE_DOWN, true);
    } else {
        if (channel->isBusy()) {
            if (!collectionTimer->isScheduled()) {
                scheduleClockEventAfter(channel->getTransmissionFinishTime(), collectionTimer);
            }
        } else {
            Packet *pkt = provider->pullPacket(gate);
            take(pkt);

            // add queuing time until now
            auto tag = pkt->removeTag<QueueInsertionTimeTag>();
            simtime_t queueTime = simTime() - tag->getInsertionTime();
            pkt->getTagForUpdate<QueueingTimeTag>()->appendTotalTimes(queueTime);

            handlePacketProcessed(pkt);
            send(pkt, "islOut");
            // transmission delay
            simtime_t transmissionFinishTime = channel->getTransmissionFinishTime();
            simtime_t transmissionTime = transmissionFinishTime - simTime();
            ASSERT(transmissionTime > 0);
            pkt->getTagForUpdate<inet::TransmissionTimeTag>()->appendTotalTimes(transmissionTime);
            // init for propagation delay
            pkt->addTagIfAbsent<SendAtTag>()->setSendAt(transmissionFinishTime);
        }
    }
    updateDisplayString();
}

void ISLInterface::handleCanPullPacketChanged(cGate *gate) {
    Enter_Method("handleCanPullPacketChanged");
    // Simulates processing delay
    // if there is currently no packet in "processing", schedule the processing of the next package
    collectPacket();
}

void ISLInterface::handlePullPacketProcessed(Packet *packet, cGate *gate, bool successful) {
    Enter_Method("handlePullPacketProcessed");
}

const char *ISLInterface::resolveDirective(char directive) const {
    static std::string result;
    switch (directive) {
        case 'p':
            result = std::to_string(numProcessedPackets);
            break;
        case 'd':
            result = std::to_string(numDroppedPackets);
            break;
        case 'l':
            result = processedTotalLength.str();
            break;
        default:
            throw cRuntimeError("Unknown directive: %c", directive);
            break;
    }
    return result.c_str();
}

}  // namespace satellite
}  // namespace flora
