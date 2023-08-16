/*
 * PacketHandlerRouting.cc
 *
 *  Created on: Feb 08, 2022
 *      Author: Robin Ohs
 */

#include "PacketHandlerRouting.h"

#include "inet/common/packet/printer/PacketPrinter.h"

namespace flora {
namespace satellite {

Define_Module(PacketHandlerRouting);

void PacketHandlerRouting::initialize(int stage) {
    ClockUserModuleMixin::initialize(stage);
    if (stage == inet::INITSTAGE_LOCAL) {
        parentModule = check_and_cast<SatelliteRouting *>(getParentModule());
        queue = check_and_cast<inet::queueing::PacketQueue *>(getParentModule()->getSubmodule("queue"));
        routing = check_and_cast<routing::RoutingBase *>(getParentModule()->getSubmodule("routing"));
        tc = check_and_cast<TopologyControlBase *>(getSystemModule()->getSubmodule("topologyControl"));

        procFinishedMsg = new cMessage("PROC-FINISHED");

        numDroppedPackets = 0;
        WATCH(numDroppedPackets);

        satIndex = parentModule->getId();

        maxQueueSize = parentModule->getSubmodule("queue")->par("packetCapacity").intValue();

        processingDelayParameter = &par("processingDelay");
        ackDelayParameter = &par("ackDelay");
    }
}

PacketHandlerRouting::~PacketHandlerRouting() {
    cancelAndDelete(procFinishedMsg);
}

void PacketHandlerRouting::handleMessage(cMessage *msg) {
    // events
    if (msg->isSelfMessage()) {
        // model processing time
        if (msg == procFinishedMsg) {
            // if there is a next pkt continue with it
            if (provider->canPullSomePacket(inputGate->getPathStartGate())) {
                collectPacket();
            } else {
                isProcessing = false;
            }
            return;
        }

        Packet *pkt = check_and_cast<Packet *>(msg);

        // handle packets designated to drop after time
        auto dropPacketTag = pkt->removeTagIfPresent<DropPacketTag>();
        if (dropPacketTag != nullptr) {
            dropPacket(pkt, dropPacketTag->getReason(), dropPacketTag->getSilent());
            return;
        }

        auto satSendTag = pkt->removeTag<SatSendTag>();
        isldirection::ISLDirection dir = satSendTag->getDir();
        int gsId = satSendTag->getGsId();
        // insert for measuring queuing at isl interface
        pkt->addTagIfAbsent<QueueInsertionTimeTag>()->setInsertionTime(simTime());
        cGate *gate = getGate(dir, gsId);
        if (gate != nullptr) {
            send(pkt, gate);
        } else {
            dropPacket(pkt, PacketDropReason::INTERFACE_DOWN, false);
        }
    } else {
        // set received on tag
        Packet *pkt = check_and_cast<Packet *>(msg);
        auto receivedOnTag = pkt->addTagIfAbsent<routing::ReceivedOnTag>();
        if (pkt->arrivedOn("groundLinkIn")) {
            receivedOnTag->setDir(isldirection::ISLDirection::GROUNDLINK);
        } else if (pkt->arrivedOn("leftIn")) {
            receivedOnTag->setDir(isldirection::ISLDirection::LEFT);
        } else if (pkt->arrivedOn("upIn")) {
            receivedOnTag->setDir(isldirection::ISLDirection::UP);
        } else if (pkt->arrivedOn("rightIn")) {
            receivedOnTag->setDir(isldirection::ISLDirection::RIGHT);
        } else if (pkt->arrivedOn("downIn")) {
            receivedOnTag->setDir(isldirection::ISLDirection::DOWN);
        }

        // update hops
        auto tag = pkt->getTagForUpdate<routing::CstRoutingTag>();
        auto hops = tag->getHops() + 1;
        tag->setHops(hops);

        // insert hop
        auto hop = routing::Hop();
        hop.type = routing::HopType::SAT;
        hop.id = satIndex;
        hop.lat = parentModule->getLatitude();
        hop.lon = parentModule->getLongitude();
        hop.alt = (int)round(parentModule->getAltitude());
        tag->appendRoute(hop);

        // update propagation delay
        simtime_t propagationDelay = simTime() - pkt->removeTag<SendAtTag>()->getSendAt();
        ASSERT(propagationDelay > 0);
        pkt->getTagForUpdate<inet::PropagationTimeTag>()->appendTotalTimes(propagationDelay);

        if (isProcessing) {  // queue packet
            routing->handleQueueSize(queue->getNumPackets() + 1, maxQueueSize);
            pkt->addTag<QueueInsertionTimeTag>();
            send(msg, "out");
        } else {  // start processing immediately
            isProcessing = true;
            processPacket(pkt);
        }
    }
}

void PacketHandlerRouting::collectPacket() {
    auto pkt = provider->pullPacket(inputGate->getPathStartGate());
    take(pkt);

    // update queuing delay
    simtime_t enqueuedAt = pkt->removeTag<QueueInsertionTimeTag>()->getInsertionTime();
    pkt->getTagForUpdate<inet::QueueingTimeTag>()->appendTotalTimes(simTime() - enqueuedAt);

    processPacket(pkt);
}

void PacketHandlerRouting::processPacket(inet::Packet *pkt) {
    ASSERT(pkt != nullptr);

    handlePacketProcessed(pkt);
    updateDisplayString();

    int64_t now = core::utils::getMillisSinceEpoch();
    pkt->addTag<ProcessPacketTag>()->setTime(now);

    // if packet came from ground, initialize it at routing module
    try {
        if (pkt->getTag<routing::ReceivedOnTag>()->getDir() == isldirection::ISLDirection::GROUNDLINK) {
            routing->preparePacket(pkt);
        }

        // update hops
        auto tag = pkt->getTag<routing::CstRoutingTag>();
        auto hops = tag->getHops();

        if (tag->getDstSat() == satIndex) {
            if (tag->getType() == routing::CstPacketType::NORMAL) {
                emit(packetReceivedSignal, pkt);
            } else {
                emit(controlPacketReceivedSignal, pkt);
            }
        }

        // handle packet
        if (hops < tag->getMaxHops()) {
            routing->handlePacket(pkt);
        } else {
            routing->handleMaxHopsReached(pkt);
        }
    } catch (const std::exception &NoSuchRouteException) {
        dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
    }

    simtime_t procTime = core::utils::getSimtimeSinceStartMillis(now) + processingDelayParameter->doubleValue();
    cancelClockEvent(procFinishedMsg);
    scheduleAfter(procTime, procFinishedMsg);
}

// void RoutingBase::recordControlPacket(inet::Packet* pkt) {
//     auto tag = pkt->removeTag<routing::CstRoutingTag>();

//     if (tag->getType() != routing::CstPacketType::CONTROL)
//         error("Can only record packets with type CstPacketType::CONTROL.");

//     // TODO: Store packet
// }

void PacketHandlerRouting::sendMessage(Packet *pkt, isldirection::ISLDirection dir, bool silent, int dstGs) {
    Enter_Method("sendMessage");
    take(pkt);

    // add processing delay if process tag was added
    auto procTag = pkt->removeTag<ProcessPacketTag>();
    simtime_t procTime = core::utils::getSimtimeSinceStartMillis(procTag->getTime());

    ASSERT(dir != isldirection::ISLDirection::GROUNDLINK || (dir == isldirection::ISLDirection::GROUNDLINK && dstGs != -1));

    auto sendOnTag = pkt->addTagIfAbsent<routing::SendOnTag>();
    sendOnTag->setDir(dir);

    bool drop = false;
    switch (dir) {
        case isldirection::ISLDirection::LEFT: {
            if (!parentModule->gate("leftOut")->isConnectedOutside()) {
                EV << "DROP PACKET -> left not connected" << endl;
                drop = true;
            }
        } break;
        case isldirection::ISLDirection::UP: {
            if (!parentModule->gate("upOut")->isConnectedOutside()) {
                EV << "DROP PACKET -> up not connected" << endl;
                drop = true;
            }
        } break;
        case isldirection::ISLDirection::RIGHT: {
            if (!parentModule->gate("rightOut")->isConnectedOutside()) {
                EV << "DROP PACKET -> right not connected" << endl;
                drop = true;
            }
        } break;
        case isldirection::ISLDirection::DOWN: {
            if (!parentModule->gate("downOut")->isConnectedOutside()) {
                EV << "DROP PACKET -> down not connected" << endl;
                drop = true;
            }
        } break;
        case isldirection::ISLDirection::GROUNDLINK: {
            // groundlink has no state currently; TODO: Add state
            pkt->removeTagIfPresent<routing::ReceivedOnTag>();
            pkt->removeTagIfPresent<routing::SendOnTag>();
            routing->wrapUpPacket(pkt);
        } break;
        default: {
            error("Unexpected direction");
        } break;
    }

    // statistics
    if (pkt->getTag<routing::CstRoutingTag>()->getType() == routing::CstPacketType::NORMAL) {
        emit(packetSentSignal, pkt);
    } else {
        emit(controlPacketSentSignal, pkt);
    }

    // get time for background processing delay
    simtime_t nextProcDelay = processingDelayParameter->doubleValue();
    simtime_t overallProcDelay = nextProcDelay + procTime;
    EV << "Processing on sat took (" << procTime << "):" << overallProcDelay << endl;
    pkt->getTagForUpdate<ProcessingTimeTag>()->appendTotalTimes(overallProcDelay);
    // drop or schedule send of packet
    if (drop) {
        auto tag = pkt->addTagIfAbsent<DropPacketTag>();
        tag->setSilent(silent);
        tag->setReason(PacketDropReason::INTERFACE_DOWN);
        scheduleClockEventAfter(overallProcDelay + ackDelayParameter->doubleValue(), pkt);
    } else {
        auto tag = pkt->addTag<SatSendTag>();
        tag->setDir(dir);
        tag->setGsId(dstGs);
        scheduleClockEventAfter(overallProcDelay, pkt);
    }
}

void PacketHandlerRouting::dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) {
    Enter_Method("dropPacket");
    take(dropPkt);

    EV << "Drop packet" << dropPkt->getName() << ": " << reason << endl;

    // add processing delay
    auto procTag = dropPkt->removeTagIfPresent<ProcessPacketTag>();
    if (procTag != nullptr) {
        simtime_t procTime = core::utils::getSimtimeSinceStartMillis(procTag->getTime());
        simtime_t nextProcDelay = processingDelayParameter->doubleValue();
        simtime_t overallProcDelay = nextProcDelay + procTime;
        dropPkt->getTagForUpdate<ProcessingTimeTag>()->appendTotalTimes(overallProcDelay);
    }

    if (!silent) {
        routing->handlePacketDrop(dropPkt, reason);
    }

    numDroppedPackets++;
    PacketProcessorBase::dropPacket(dropPkt, reason);
    updateDisplayString();
}

cGate *PacketHandlerRouting::getGate(isldirection::ISLDirection dir, int gsId) {
    cGate *outputGate = nullptr;
    switch (dir) {
        case isldirection::ISLDirection::LEFT: {
            outputGate = gate("leftOut");
        } break;
        case isldirection::ISLDirection::UP: {
            outputGate = gate("upOut");
        } break;
        case isldirection::ISLDirection::RIGHT: {
            outputGate = gate("rightOut");
        } break;
        case isldirection::ISLDirection::DOWN: {
            outputGate = gate("downOut");
        } break;
        case isldirection::ISLDirection::GROUNDLINK: {
            int gateIndex = routing->getGroundlinkIndex(satIndex, gsId);
            if (gateIndex == -1) {
                return nullptr;
            }
            outputGate = gate("groundLinkOut", gateIndex);
        } break;
        default: {
            error("Unexpected gate");
        } break;
    }
    ASSERT(outputGate != nullptr);
    return outputGate;
}

void PacketHandlerRouting::handleCanPullPacketChanged(cGate *gate) {
    Enter_Method("handleCanPullPacketChanged");
    if (provider->canPullSomePacket(inputGate->getPathStartGate()) && !isProcessing) {
        collectPacket();
    }
}

void PacketHandlerRouting::handlePullPacketProcessed(Packet *packet, cGate *gate, bool successful) {
    Enter_Method("handlePullPacketProcessed");
}

const char *PacketHandlerRouting::resolveDirective(char directive) const {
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
