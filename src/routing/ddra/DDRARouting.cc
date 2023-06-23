/*
 * DDRARouting.cc
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#include "DDRARouting.h"

namespace flora {
namespace routing {
namespace ddra {

Define_Module(DDRARouting);

void DDRARouting::initialize(int stage) {
    ClockUserModuleMixin::initialize(stage);

    if (stage == INITSTAGE_LOCAL) {
        broadcastId = 0;
        queueThreshold = par("queueThreshold");
        timeSliceInterval = par("timeSliceLength").doubleValue();
        timeSliceTimer = new ClockEvent("TimeSliceTimer");
        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    } else if (stage == INITSTAGE_ROUTING_PROTOCOLS) {
        // init state map
        int constellationSize = topologyControl->getNumberOfSatellites();
        state = std::unordered_map<int, SatelliteState>();
        state.reserve(constellationSize);
        for (size_t i = 0; i < constellationSize; i++) {
            state[i] = SatelliteState{};
        }
    }
}

void DDRARouting::handleMessage(cMessage *msg) {
    if (msg == timeSliceTimer) {
        int constellationSize = topologyControl->getNumberOfSatellites();
        auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
        for (size_t satId = 0; satId < constellationSize; satId++) {
            SatelliteState &satState = state.at(satId);
            satState.congestedSats.clear();
            satState.congestedMsgSent = false;
            satState.leftDrops = 0;
            satState.upDrops = 0;
            satState.rightDrops = 0;
            satState.downDrops = 0;
            calculateRoutingTable(costMatrix, satId);
        }
        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    }
}

void DDRARouting::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    int constellationSize = topologyControl->getNumberOfSatellites();
    auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());

    for (size_t satId = 0; satId < constellationSize; satId++) {
        calculateRoutingTable(costMatrix, satId);
    }
}

void DDRARouting::calculateRoutingTable(std::vector<std::vector<int>> &costMatrix, int satId) {
    auto sat = topologyControl->getSatellite(satId);
    auto forwardingTable = static_cast<ForwardingTable *>(sat->getSubmodule("forwardingTable"));
    forwardingTable->clearRoutes();
    // run dijkstra to get shortest path to all satellites
    core::dspa::DijkstraResultFull dijkstraResultFull = core::dspa::runDijkstraFull(costMatrix, satId);
    for (size_t gsId = 0; gsId < topologyControl->getNumberOfGroundstations(); gsId++) {
        auto gs = topologyControl->getGroundstationInfo(gsId);

        // get lastSatellite with shortest distance
        int nearestSat;
        try {
            nearestSat = core::dspa::getNearestId(dijkstraResultFull, gs->getSatellites());
        } catch (const core::UnroutableException &ure) {
            continue;
        }

        // update forwarding table accordingly
        if (nearestSat == satId) {
            forwardingTable->setRoute(gsId, isldirection::GROUNDLINK);
        } else {
            int nextSatId = core::dspa::reconstructPath(dijkstraResultFull, nearestSat)[1];
            if (sat->hasLeftSat() && sat->getLeftSatId() == nextSatId) {
                forwardingTable->setRoute(gsId, isldirection::LEFT);
            } else if (sat->hasUpSat() && sat->getUpSatId() == nextSatId) {
                forwardingTable->setRoute(gsId, isldirection::UP);
            } else if (sat->hasRightSat() && sat->getRightSatId() == nextSatId) {
                forwardingTable->setRoute(gsId, isldirection::RIGHT);
            } else if (sat->hasDownSat() && sat->getDownSatId() == nextSatId) {
                forwardingTable->setRoute(gsId, isldirection::DOWN);
            } else {
                error("Path not found.");
            }
        }
    }
#ifndef NDEBUG
    forwardingTable->printForwardingTable();
#endif
}

ISLDirection DDRARouting::routePacket(inet::Ptr<const RoutingHeader> rh, SatelliteRouting *callerSat) {
    Enter_Method("routePacket");
    auto forwardingTable = static_cast<ForwardingTable *>(callerSat->getSubmodule("forwardingTable"));
    return forwardingTable->getNextHop(rh->getDstGs());
}

void DDRARouting::handleMessage(inet::Packet *pkt, SatelliteRouting *callerSat) {
    Enter_Method("handleMessage");
    if (strcmp(pkt->getName(), "DDRA-CONGESTED") == 0) {
        // update state of satellite
        int satId = callerSat->getId();
        SatelliteState &satState = state.at(satId);
        int congestedSatId = pkt->peekAtFront<RoutingHeader>()->getSrcSat();
        EV << "Satellite " << satId << " received congested notification from " << congestedSatId << endl;
        satState.congestedSats.emplace(congestedSatId);
        EV << " -> " << satId << "'s known congested sats: " << flora::core::utils::set::toString(satState.congestedSats.begin(), satState.congestedSats.end()) << endl;

        // update routing table
        int constellationSize = topologyControl->getNumberOfSatellites();
        auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
        for (int id : satState.congestedSats) {
            costMatrix[satId][id] = INT_MAX;
        }
        calculateRoutingTable(costMatrix, satId);
    } else if (strcmp(pkt->getName(), "DDRA-LINK-FAILURE") == 0) {
        int satId = callerSat->getId();
        auto tag = pkt->getTag<DDRAProtocolTag>();
        int src = tag->getSrc();
        int dst = tag->getDst();

        EV << satId << " received that " << src << " has no longer a connection to " << dst << endl;

        int constellationSize = topologyControl->getNumberOfSatellites();
        auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
        costMatrix[src][dst] = INT_MAX;
        calculateRoutingTable(costMatrix, satId);
    } else {
        error("unhandled message");
    }
}

inet::Packet *DDRARouting::handlePacketDrop(const Packet *pkt, SatelliteRouting *callerSat, PacketDropReason reason) {
    Enter_Method("handlePacketDrop");
    int satId = callerSat->getId();
    SatelliteState &satState = state.at(satId);
    if (reason != PacketDropReason::INTERFACE_DOWN) {
        return nullptr;
    }
    ISLDirection direction = pkt->getTag<SendOnTag>()->getDir();
    int dropId = -1;
    switch (direction) {
        case ISLDirection::LEFT: {
            satState.leftDrops += 1;
            if (satState.leftDrops == 3 && callerSat->hasLeftSat()) {
                dropId = callerSat->getLeftSatId();
            }
        } break;
        case ISLDirection::UP: {
            satState.upDrops += 1;
            if (satState.upDrops == 3 && callerSat->hasUpSat()) {
                dropId = callerSat->getUpSatId();
            }
        } break;
        case ISLDirection::RIGHT: {
            satState.rightDrops += 1;
            if (satState.rightDrops == 3 && callerSat->hasRightSat()) {
                dropId = callerSat->getRightSatId();
            }
        } break;
        case ISLDirection::DOWN: {
            satState.downDrops += 1;
            if (satState.downDrops == 3 && callerSat->hasDownSat()) {
                dropId = callerSat->getDownSatId();
            }
        } break;
        case ISLDirection::GROUNDLINK: {
            error("Unexpected value in SendOnTag");
        } break;
        default:
            break;
    }

    if (dropId != -1) {
        // update routing table
        int constellationSize = topologyControl->getNumberOfSatellites();
        auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
        costMatrix[satId][dropId] = INT_MAX;
        calculateRoutingTable(costMatrix, satId);

        inet::Packet *pkt = createTransportPacket(satId, "DDRA-LINK-FAILURE");
        auto tag = pkt->addTag<DDRAProtocolTag>();
        tag->setSrc(satId);
        tag->setDst(dropId);
        return pkt;
    }

    return nullptr;
}

inet::Packet *DDRARouting::handleQueueSize(SatelliteRouting *callerSat, int queueSize, int maxQueueSize) {
    Enter_Method("handleQueueSize");
    int satId = callerSat->getId();
    SatelliteState &satState = state.at(satId);

    if (queueSize > queueThreshold && !satState.congestedMsgSent) {
        satState.congestedMsgSent = true;
        inet::Packet *transportPacket = createTransportPacket(satId, "DDRA-CONGESTED");
        return transportPacket;
    } else if (queueSize < queueThreshold && satState.congestedMsgSent) {
        satState.congestedMsgSent = false;
    }
    return nullptr;
}

inet::Packet *DDRARouting::createTransportPacket(int srcId, const char *name) {
    // create header for pkt
    auto data = makeShared<ByteCountChunk>(B(1000));
    auto dataPacket = new Packet(name, data);  // create new packet with data
    auto header = makeShared<RoutingHeader>();
    header->setTos(ToS::HIGH);
    header->setType(Type::SBroadcast);
    header->setIdent(broadcastId);
    broadcastId++;
    header->setTTL(1);
    header->setSrcGs(-1);
    header->setDstGs(-1);
    header->setSrcSat(srcId);
    header->setDstSat(-1);
    header->setChunkLength(B(20));
    header->setTotalLength(dataPacket->getTotalLength() + B(20));
    dataPacket->insertAtFront(header);
    return dataPacket;
}

}  // namespace ddra
}  // namespace routing
}  // namespace flora
