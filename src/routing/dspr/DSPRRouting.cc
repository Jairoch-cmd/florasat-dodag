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

void DSPRRouting::handlePacket(inet::Packet* pkt) {
    Enter_Method("handlePacket");
    auto header = pkt->getTag<routing::CstRoutingTag>();
    int dstGs = header->getDstGs();

    if (costMatrix.empty()) {
        int numSats = topologyControl->getNumberOfSatellites();
        costMatrix = core::dspa::buildShortestPathCostMatrix(numSats, topologyControl->getSatellites());
    }

    // run dijkstra to get shortest path to all satellites
    core::dspa::DijkstraResultFull dijkstraResultFull = core::dspa::runDijkstraFull(costMatrix, satId);
    auto gs = topologyControl->getGroundstationInfo(dstGs);

    // get lastSatellite with shortest distance
    int nearestSat = nearestSat = core::dspa::getNearestId(dijkstraResultFull, gs->getSatellites());

    // check if nearestSat was found
    if (nearestSat == -1) {
        sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
        return;
    }

    // forward packet
    if (nearestSat == satId) {
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
    } else {
        int nextSatId = core::dspa::reconstructPath(dijkstraResultFull, nearestSat)[1];
        if (sat->hasLeftSat() && sat->getLeftSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::LEFT, false, -1);
        } else if (sat->hasUpSat() && sat->getUpSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::UP, false, -1);
        } else if (sat->hasRightSat() && sat->getRightSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::RIGHT, false, -1);
        } else if (sat->hasDownSat() && sat->getDownSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::DOWN, false, -1);
        } else {
            error("Path not found.");
        }
    }
}

void DSPRRouting::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    costMatrix.clear();
}

}  // namespace routing
}  // namespace flora
