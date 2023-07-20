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
    // ActivePacketSinkBase::initialize(stage);
    if (stage == INITSTAGE_LOCAL) {
        groundStationId = getParentModule()->getIndex();
        numGroundStations = getSystemModule()->getSubmoduleVectorSize("groundStation");
        topologycontrol = check_and_cast<topologycontrol::TopologyControlBase *>(getSystemModule()->getSubmodule("topologyControl"));
        routingTable = check_and_cast<networklayer::ConstellationRoutingTable *>(getSystemModule()->getSubmodule("constellationRoutingTable"));
        routingModule = check_and_cast<routing::RoutingBase *>(getSystemModule()->getSubmodule("loRaGW", 0)->getSubmodule("routing"));

        maxHops = par("maxHops").intValue();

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
    EV << "Received: " << numReceived << endl;
    EV << "Hop count, min:    " << hopCountStats.getMin() << endl;
    EV << "Hop count, max:    " << hopCountStats.getMax() << endl;
    EV << "Hop count, mean:   " << hopCountStats.getMean() << endl;
    EV << "Hop count, stddev: " << hopCountStats.getStddev() << endl;

    EV << "E2E delay, min:    " << e2eDelayStats.getMin() << endl;
    EV << "E2E delay, max:    " << e2eDelayStats.getMax() << endl;
    EV << "E2E delay, mean:   " << e2eDelayStats.getMean() << endl;
    EV << "E2E delay, stddev: " << e2eDelayStats.getStddev() << endl;

    recordScalar("#sent", numSent);
    recordScalar("#received", numReceived);

    hopCountStats.recordAs("hop count");
    e2eDelayStats.recordAs("e2e delay");
}

void PacketGenerator::handleMessage(cMessage *msg) {
    auto pkt = check_and_cast<inet::Packet *>(msg);
    if (msg->arrivedOn("satelliteLink$i")) {
        decapsulate(pkt);
        pkt->addTagIfAbsent<InterfaceInd>()->setInterfaceId(101);
        send(pkt, "transportOut");
    } else if (pkt->arrivedOn("transportIn")) {
        auto frame = pkt->peekAtFront<Ipv4Header>();
        // EV << "RCVD: " << frame->getSrcAddress() << "->" << frame->getDestAddress() << endl;
        // auto frame = pkt->peekAtFront<TransportHeader>();
        int dstGs = routingTable->getGroundstationFromAddress(L3Address(frame->getDestAddress()));

        // EV << "Send to " << dstGs << endl;

        std::pair<int, int> satPair = routingModule->calculateFirstAndLastSatellite(groundStationId, dstGs);
        int firstSat = satPair.first;
        int lastSat = satPair.second;
        int gateIndex = topologycontrol->getGroundstationSatConnection(groundStationId, firstSat).gsGateIndex;

        cGate *satLink = gate("satelliteLink$o", gateIndex);
        if (satLink->getTransmissionChannel()->isBusy()) {
            auto &tag = pkt->addTagIfAbsent<GroundLinkTag>();
            tag->setDstGs(dstGs);
            tag->setFirstSat(firstSat);
            tag->setLastSat(lastSat);
            tag->setGateIndex(gateIndex);
            scheduleAt(satLink->getTransmissionChannel()->getTransmissionFinishTime(), pkt);
        } else {
            encapsulate(pkt, dstGs, firstSat, lastSat);
            send(pkt, satLink);
        }
    } else if (msg->isSelfMessage()) {
        auto tag = pkt->getTag<GroundLinkTag>();
        auto gateIndex = tag->getGateIndex();
        cGate *satLink = gate("satelliteLink$o", gateIndex);
        if (satLink->getTransmissionChannel()->isBusy()) {
            scheduleAt(satLink->getTransmissionChannel()->getTransmissionFinishTime(), pkt);
        } else if (!satLink->isConnectedOutside()) {
            // reset pkt and start sending again -> has arrived on transportIn
            pkt->removeTag<GroundLinkTag>();
            pkt->setArrival(getId(), gate("transportIn")->getId());
            handleMessage(pkt);
        } else {
            auto dstGs = tag->getDstGs();
            auto firstSat = tag->getFirstSat();
            auto lastSat = tag->getLastSat();
            pkt->removeTag<GroundLinkTag>();
            encapsulate(pkt, dstGs, firstSat, lastSat);
            send(pkt, satLink);
        }
    } else {
        error("Unexpected gate");
    }
}

void PacketGenerator::encapsulate(Packet *packet, int dstGs, int firstSat, int lastSat) {
    auto routingTag = packet->addTagIfAbsent<routing::CstRoutingTag>();
    routingTag->setType(flora::routing::CstPacketType::NORMAL);
    routingTag->setSrcGs(groundStationId);
    routingTag->setDstGs(dstGs);
    routingTag->setMaxHops(maxHops);
    routingTag->setTimestamp(simTime().inUnit(SimTimeUnit::SIMTIME_MS));

    numSent++;
    sentBytes += packet->getTotalLength();
    emit(packetSentSignal, packet);
}

void PacketGenerator::decapsulate(Packet *packet) {
    auto routingTag = packet->removeTag<routing::CstRoutingTag>();

    VALIDATE(routingTag->getDstGs() == groundStationId);

    hopCountVector.record(routingTag->getHops());
    hopCountStats.collect(routingTag->getHops());

    double receivedAt = simTime().inUnit(SimTimeUnit::SIMTIME_MS);
    auto e2e = receivedAt - routingTag->getTimestamp();

    e2eDelayVector.record(e2e);
    e2eDelayStats.collect(e2e);

    numReceived++;
    receivedBytes += packet->getTotalLength();
    emit(packetReceivedSignal, packet);
}

}  // namespace flora
