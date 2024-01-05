/*
 * DsprRouting.cc
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#include "DSPRRouting.h"

namespace flora {
namespace routing {
namespace dspr {

Define_Module(DSPRRouting);

void DSPRRouting::preparePacket(inet::Packet *pkt) {
    Enter_Method("preparePacket");
    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();
    int lastSat = cstHeader->getDstSat();
    if (!assignRoute(pkt, std::set<int>{lastSat})) {
        // if no route was found
        throw routing::core::NoSuchRouteException(cstHeader->getDstGs());
    }
}

void DSPRRouting::handlePacket(inet::Packet *pkt) {
    Enter_Method("handlePacket");

    auto header = pkt->removeAtFront<DSPRRoutingHeader>();
    int hop = header->getHop();
    int dstGs = header->getDstGs();
    int routeLength = header->getRouteArraySize();
    header->setHop(hop + 1);
    pkt->insertAtFront(header);

    EV << "We are at hop " << hop << " the route is " << routeLength << " long" << endl;
    EV << "Next hops: ";
    for (size_t i = 0; i < routeLength; i++) {
        EV << header->getRoute(i) << ",";
    }
    EV << endl;

    if (hop >= routeLength) {
        if (getGroundlinkIndex(satId, dstGs) != -1) {
            sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
        } else {
            EV << "Route expired. Reroute..." << endl;
            std::set<int> sats = topologyControl->getGroundstationInfo(dstGs)->getSatellites();
            pkt->removeAtFront<DSPRRoutingHeader>();
            // try to find new route
            if (assignRoute(pkt, sats)) {
                // if new route was found
                handlePacket(pkt);
            } else {
                // if no new route exists
                sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
            }
        }
    } else {
        int nextSatId = header->getRoute(hop);
        // forward packet
        if (sat->hasLeftSat() && sat->getLeftSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::LEFT, false, -1);
        } else if (sat->hasUpSat() && sat->getUpSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::UP, false, -1);
        } else if (sat->hasRightSat() && sat->getRightSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::RIGHT, false, -1);
        } else if (sat->hasDownSat() && sat->getDownSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::DOWN, false, -1);
        } else {
            EV << "Route expired. Reroute..." << endl;
            std::set<int> sats = topologyControl->getGroundstationInfo(dstGs)->getSatellites();
            pkt->removeAtFront<DSPRRoutingHeader>();
            // try to find new route
            if (assignRoute(pkt, sats)) {
                // if new route was found
                handlePacket(pkt);
            } else {
                // if no new route exists
                sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
            }
        }
    }
}

void DSPRRouting::wrapUpPacket(inet::Packet *pkt) {
    Enter_Method("wrapUpPacket");

    if (pkt->getTag<routing::CstRoutingTag>()->getType() == routing::CstPacketType::NORMAL) {
        auto header = pkt->removeAtFront<DSPRRoutingHeader>();
    }
}

void DSPRRouting::handleTopologyChange(bool topologyChanges) {
    Enter_Method("handleTopologyChange");
    if (topologyChanges) {
        costMatrix.clear();
    }
}

bool DSPRRouting::assignRoute(inet::Packet *pkt, const std::set<int> &pSats) {
    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();

    if (pSats.empty()) {
        return false;
    }

    if (costMatrix.empty()) {
        int numSats = topologyControl->getNumberOfSatellites();
        costMatrix = core::dspa::buildShortestPathCostMatrix(numSats, topologyControl->getSatellites());
    }

    // run dijkstra to get shortest path to all satellites
    core::dspa::DijkstraResultEarlyAbort dijkstraEarlyAbort = core::dspa::runDijkstraEarlyAbort(costMatrix, satId, pSats);
    std::vector<int> path = core::dspa::reconstructPath(dijkstraEarlyAbort);

    if (path.empty()) {
        return false;
    }

    // get header
    inet::Ptr<flora::routing::dspr::DSPRRoutingHeader> dsprHeader = makeShared<DSPRRoutingHeader>();

    // set header fields
    dsprHeader->setDstGs(cstHeader->getDstGs());
    dsprHeader->setChunkLength(B(40));
    dsprHeader->setHop(0);
    int pathLength = std::max(path.size() - 1, (size_t)0);
    EV << "Calculated route:" << endl;
    dsprHeader->setRouteArraySize(pathLength);
    for (size_t i = 0; i < pathLength; i++) {
        dsprHeader->setRoute(i, path[i + 1]);
        EV << path[i + 1] << ",";
    }
    EV << endl;

    pkt->insertAtFront(dsprHeader);

    return true;
}

}  // namespace dspr
}  // namespace routing
}  // namespace flora
