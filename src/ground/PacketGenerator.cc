/*
 * PacketGenerator.cc
 *
 *  Created on: Feb 08, 2023
 *      Author: Robin Ohs
 */

#include "PacketGenerator.h"

namespace flora {

Define_Module(PacketGenerator);

void PacketGenerator::initialize(int stage) {
    if (stage == INITSTAGE_LOCAL) {
        // local
        groundStationId = getParentModule()->getIndex();
        numGroundStations = getSystemModule()->getSubmoduleVectorSize("groundStation");
        maxHops = par("maxHops").intValue();

        // cached ptrs
        topologycontrol = check_and_cast<topologycontrol::TopologyControlBase *>(getSystemModule()->getSubmodule("topologyControl"));
        routingTable = check_and_cast<networklayer::ConstellationRoutingTable *>(getSystemModule()->getSubmodule("constellationRoutingTable"));
        routingModule = check_and_cast<routing::RoutingBaseGs *>(getParentModule()->getSubmodule("routing"));
        packetRecorder = check_and_cast<statistics::PacketRecorder *>(getSystemModule()->getSubmodule("packetRecorder"));
        parentModule = check_and_cast<ground::GroundStationRoutingBase *>(getParentModule());

        // statistics
        numSent = 0;
        numReceived = 0;
        sentBytes = B(0);
        receivedBytes = B(0);
        WATCH(numSent);
        WATCH(numReceived);
        WATCH(sentBytes);
        WATCH(receivedBytes);
    }
    // else if (stage == INITSTAGE_QUEUEING) {
    //     if (provider->canPullSomePacket(inputGate->getPathStartGate())) {
    //         collectPacket();
    //     }
    // }
}

void PacketGenerator::finish() {
    // This function is called by OMNeT++ at the end of the simulation.
    EV << "Sent:     " << numSent << endl;
    EV << "Sent:     " << numSent << endl;
    EV << "Dropped: " << numDropped << endl;
    EV << "Hop count, min:    " << hopCountStats.getMin() << endl;
    EV << "Hop count, max:    " << hopCountStats.getMax() << endl;
    EV << "Hop count, mean:   " << hopCountStats.getMean() << endl;
    EV << "Hop count, stddev: " << hopCountStats.getStddev() << endl;

    EV << "E2E delay, min:    " << e2eDelayStats.getMin() << endl;
    EV << "E2E delay, max:    " << e2eDelayStats.getMax() << endl;
    EV << "E2E delay, mean:   " << e2eDelayStats.getMean() << endl;
    EV << "E2E delay, stddev: " << e2eDelayStats.getStddev() << endl;

    EV << "Propagation delay, min:    " << propDelayStats.getMin() << endl;
    EV << "Propagation delay, max:    " << propDelayStats.getMax() << endl;
    EV << "Propagation delay, mean:   " << propDelayStats.getMean() << endl;
    EV << "Propagation delay, stddev: " << propDelayStats.getStddev() << endl;

    EV << "Queueing delay, min:    " << queueingDelayStats.getMin() << endl;
    EV << "Queueing delay, max:    " << queueingDelayStats.getMax() << endl;
    EV << "Queueing delay, mean:   " << queueingDelayStats.getMean() << endl;
    EV << "Queueing delay, stddev: " << queueingDelayStats.getStddev() << endl;

    EV << "Transmission delay, min:    " << transDelayStats.getMin() << endl;
    EV << "Transmission delay, max:    " << transDelayStats.getMax() << endl;
    EV << "Transmission delay, mean:   " << transDelayStats.getMean() << endl;
    EV << "Transmission delay, stddev: " << transDelayStats.getStddev() << endl;

    EV << "Processing delay, min:    " << procDelayStats.getMin() << endl;
    EV << "Processing delay, max:    " << procDelayStats.getMax() << endl;
    EV << "Processing delay, mean:   " << procDelayStats.getMean() << endl;
    EV << "Processing delay, stddev: " << procDelayStats.getStddev() << endl;

    recordScalar("#sent", numSent);
    recordScalar("#received", numReceived);

    hopCountStats.recordAs("hop count");
    e2eDelayStats.recordAs("e2e delay");
    queueingDelayStats.recordAs("queuing delay");
    transDelayStats.recordAs("transmission delay");
    procDelayStats.recordAs("processing delay");
}

void PacketGenerator::handleMessage(cMessage *msg) {
    auto pkt = check_and_cast<inet::Packet *>(msg);
    if (msg->arrivedOn("satelliteLink$i")) {
        // update propagation delay
        simtime_t propagationDelay = simTime() - pkt->removeTag<SendAtTag>()->getSendAt();
        ASSERT(propagationDelay > 0);
        pkt->getTagForUpdate<inet::PropagationTimeTag>()->appendTotalTimes(propagationDelay);

        // insert hop
        auto routingTag = pkt->getTagForUpdate<routing::CstRoutingTag>();
        auto hop = routing::Hop();
        hop.type = routing::HopType::GS;
        hop.id = groundStationId;
        hop.lat = parentModule->getLatitude();
        hop.lon = parentModule->getLongitude();
        hop.alt = (int)round(parentModule->getAltitude());
        routingTag->appendRoute(hop);

        // check if this groundstation is destination
        if (groundStationId != routingTag->getDstGs()) {
            numDropped++;
            numDroppedVector.record(numDropped);
            packetRecorder->recordPacket(pkt, PacketDropReason::NOT_ADDRESSED_TO_US);
            delete pkt;
            return;
        }

        packetRecorder->recordPacket(pkt);

        if (routingTag->getType() == routing::CstPacketType::NORMAL) {
            decapsulate(pkt);
            // fix for packet interception and feed in; TODO: Should be handled better.
            pkt->addTagIfAbsent<InterfaceInd>()->setInterfaceId(101);
            send(pkt, "transportOut");
        } else if (routingTag->getType() == routing::CstPacketType::CONTROL) {
            routingModule->handlePacket(pkt);
            delete pkt;
        } else {
            error("Unimplemented");
        }
    } else if (pkt->arrivedOn("transportIn")) {
        auto frame = pkt->peekAtFront<Ipv4Header>();
        int dstGs = routingTable->getGroundstationFromAddress(L3Address(frame->getDestAddress()));

        encapsulate(pkt, dstGs);

        // determine first and last sat
        int firstSat = -1;
        int lastSat = -1;
        try {
            std::pair<int, int> satPair = routingModule->calculateFirstAndLastSatellite(dstGs);
            firstSat = satPair.first;
            lastSat = satPair.second;
        } catch (const std::exception &NoSuchRouteException) {
            numDropped++;
            numDroppedVector.record(numDropped);
            packetRecorder->recordPacket(pkt, PacketDropReason::NO_ROUTE_FOUND);
            delete pkt;
            return;
        }

        ASSERT(firstSat != -1 && lastSat != -1);

        int gateIndex = topologycontrol->getGroundstationSatConnection(groundStationId, firstSat).gsGateIndex;
        cGate *satLink = gate("satelliteLink$o", gateIndex);
        cChannel *channel = satLink->getTransmissionChannel();
        if (channel->isBusy()) {
            auto tag = pkt->addTagIfAbsent<GroundLinkTag>();
            tag->setGateIndex(gateIndex);
            scheduleAt(channel->getTransmissionFinishTime(), pkt);
        } else {
            send(pkt, satLink);
            // transmission delay
            simtime_t transmissionFinishTime = channel->getTransmissionFinishTime();
            simtime_t transmissionTime = transmissionFinishTime - simTime();
            ASSERT(transmissionTime > 0);
            pkt->getTagForUpdate<inet::TransmissionTimeTag>()->appendTotalTimes(transmissionTime);
            // init for propagation delay
            pkt->addTagIfAbsent<SendAtTag>()->setSendAt(transmissionFinishTime);
        }
    } else if (msg->isSelfMessage()) {
        auto tag = pkt->getTag<GroundLinkTag>();
        auto gateIndex = tag->getGateIndex();
        cGate *satLink = gate("satelliteLink$o", gateIndex);
        cChannel *channel = satLink->getTransmissionChannel();
        if (satLink->getTransmissionChannel()->isBusy()) {
            scheduleAt(channel->getTransmissionFinishTime(), pkt);
        } else if (!satLink->isConnectedOutside()) {
            // reset pkt and start sending again -> has arrived on transportIn
            pkt->removeTag<GroundLinkTag>();
            pkt->removeTag<inet::CreationTimeTag>();
            pkt->removeTag<inet::QueueingTimeTag>();
            pkt->removeTag<inet::ProcessingTimeTag>();
            pkt->removeTag<inet::TransmissionTimeTag>();
            pkt->removeTag<inet::PropagationTimeTag>();
            pkt->removeTag<routing::CstRoutingTag>();
            pkt->setArrival(getId(), gate("transportIn")->getId());
            handleMessage(pkt);
        } else {
            pkt->removeTag<GroundLinkTag>();
            send(pkt, satLink);
            // transmission delay
            simtime_t transmissionFinishTime = channel->getTransmissionFinishTime();
            simtime_t transmissionTime = transmissionFinishTime - simTime();
            ASSERT(transmissionTime > 0);
            pkt->getTagForUpdate<inet::TransmissionTimeTag>()->appendTotalTimes(transmissionTime);
            // init for propagation delay
            pkt->addTagIfAbsent<SendAtTag>()->setSendAt(transmissionFinishTime);
        }
    } else {
        error("Unexpected gate");
    }
}

void PacketGenerator::encapsulate(Packet *packet, int dstGs) {
    packet->addTagIfAbsent<inet::CreationTimeTag>();
    packet->addTagIfAbsent<inet::QueueingTimeTag>();
    packet->addTagIfAbsent<inet::ProcessingTimeTag>();
    packet->addTagIfAbsent<inet::TransmissionTimeTag>();
    packet->addTagIfAbsent<inet::PropagationTimeTag>();

    auto routingTag = packet->addTagIfAbsent<routing::CstRoutingTag>();
    routingTag->setType(flora::routing::CstPacketType::NORMAL);
    routingTag->setSrcGs(groundStationId);
    routingTag->setDstGs(dstGs);
    routingTag->setMaxHops(maxHops);
    // insert hop
    auto hop = routing::Hop();
    hop.type = routing::HopType::GS;
    hop.id = groundStationId;
    hop.lat = parentModule->getLatitude();
    hop.lon = parentModule->getLongitude();
    hop.alt = (int)round(parentModule->getAltitude());
    routingTag->appendRoute(hop);

    numSent++;
    sentBytes += packet->getTotalLength();
    emit(packetSentSignal, packet);
}

void PacketGenerator::decapsulate(Packet *packet) {
    auto routingTag = packet->removeTag<routing::CstRoutingTag>();

    // hop count (+ final hop from sat to this gs)
    hopCountVector.record(routingTag->getHops() + 1);
    hopCountStats.collect(routingTag->getHops() + 1);

    // E2E delay
    int64_t e2eDelay = (simTime() - packet->removeTag<inet::CreationTimeTag>()->getCreationTime()).inUnit(SimTimeUnit::SIMTIME_US);
    e2eDelayVector.record(e2eDelay);
    e2eDelayStats.collect(e2eDelay);

    // Queuing delay
    int64_t queueDelay = 0;
    auto queueingTag = packet->removeTag<inet::QueueingTimeTag>();
    for (size_t i = 0; i < queueingTag->getTotalTimesArraySize(); i++) {
        queueDelay += queueingTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }
    queueingDelayVector.record(queueDelay);
    queueingDelayStats.collect(queueDelay);

    // Processing delay
    int64_t procDelay = 0;
    auto procTag = packet->removeTag<inet::ProcessingTimeTag>();
    for (size_t i = 0; i < procTag->getTotalTimesArraySize(); i++) {
        procDelay += procTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }
    procDelayVector.record(procDelay);
    procDelayStats.collect(procDelay);

    // Transmission delay
    int64_t transDelay = 0;
    auto transTag = packet->removeTag<inet::TransmissionTimeTag>();
    for (size_t i = 0; i < transTag->getTotalTimesArraySize(); i++) {
        transDelay += transTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }
    transDelayVector.record(transDelay);
    transDelayStats.collect(transDelay);

    // Propagation delay
    int64_t propDelay = 0;
    auto propTag = packet->removeTag<inet::PropagationTimeTag>();
    for (size_t i = 0; i < propTag->getTotalTimesArraySize(); i++) {
        propDelay += propTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }
    propDelayVector.record(propDelay);
    propDelayStats.collect(propDelay);

    EV_DEBUG << "Results of " << packet << endl;
    EV_DEBUG << "E2E: " << e2eDelay << endl;
    EV_DEBUG << "Transmission delay: " << transDelay << endl;
    EV_DEBUG << "Propagation delay: " << propDelay << endl;
    EV_DEBUG << "Queue delay: " << queueDelay << endl;
    EV_DEBUG << "Processing delay: " << procDelay << endl;

    numReceived++;
    receivedBytes += packet->getTotalLength();
    emit(packetReceivedSignal, packet);
}

}  // namespace flora
