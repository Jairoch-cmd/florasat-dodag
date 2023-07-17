/*
 * DsprRouting.cc
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#include "DSPRRouting.h"

namespace flora {
namespace routing {

Define_Module(DSPRRouting);

void DSPRRouting::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    auto forwardingTable = static_cast<ForwardingTable*>(sat->getSubmodule("forwardingTable"));
    forwardingTable->clearRoutes();

    int sId = sat->getId();
    // generate cost matrix for topology
    auto costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

    // run dijkstra to get shortest path to all satellites
    core::dspa::DijkstraResultFull dijkstraResultFull = core::dspa::runDijkstraFull(costMatrix, sId);
    for (size_t gsId = 0; gsId < topologyControl->getNumberOfGroundstations(); gsId++) {
        auto gs = topologyControl->getGroundstationInfo(gsId);

        // get lastSatellite with shortest distance
        int nearestSat;
        try {
            nearestSat = core::dspa::getNearestId(dijkstraResultFull, gs->getSatellites());
        } catch (const core::UnroutableException& ure) {
            continue;
        }

        // update forwarding table accordingly
        if (nearestSat == sId) {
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

void DSPRRouting::preparePacket(inet::Packet* pkt) {
    Enter_Method("preparePacket");

    auto cstHeader = pkt->peekAtFront<CstRoutingHeader>();
    auto dsprHeader = makeShared<DSPRRoutingHeader>();
    dsprHeader->setDstGs(cstHeader->getDstGs());
    dsprHeader->setTTL(maxHops);
    dsprHeader->setChunkLength(B(8));
    pkt->insertAtFront(dsprHeader);
}

void DSPRRouting::wrapUpPacket(inet::Packet* pkt) {
    Enter_Method("wrapUpPacket");

    auto header = pkt->removeAtFront<DSPRRoutingHeader>();
    // TODO: Record remaining hops
}

void DSPRRouting::handlePacket(satellite::PacketSender* sender, inet::Packet* pkt) {
    Enter_Method("handlePacket");
    
    auto header = pkt->removeAtFront<DSPRRoutingHeader>();
    int dstGs = header->getDstGs();
    int ttl = header->getTTL() - 1;
    header->setTTL(ttl);
    pkt->insertAtFront(header);

    auto forwardingTable = static_cast<ForwardingTable*>(sat->getSubmodule("forwardingTable"));
    try {
        ISLDirection dir = forwardingTable->getNextHop(dstGs);
        if (dir == ISLDirection::GROUNDLINK) {
            sender->sendMessage(pkt, dir, false, dstGs);
        } else if(ttl <= 0) {
            sender->dropPacket(pkt, PacketDropReason::HOP_LIMIT_REACHED, false);
        } else {
            sender->sendMessage(pkt, dir, false, -1);
        }
    } catch (const routing::core::NoSuchRouteException& nsre) {
        sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
    }
}

}  // namespace routing
}  // namespace flora
