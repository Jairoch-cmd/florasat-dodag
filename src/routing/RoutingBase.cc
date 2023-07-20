/*
 * RoutingBase.cc
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#include "RoutingBase.h"

namespace flora {
namespace routing {

void RoutingBase::initialize(int stage) {
    if (stage == inet::INITSTAGE_LOCAL) {
        topologyControl = check_and_cast<topologycontrol::TopologyControlBase*>(getSystemModule()->getSubmodule("topologyControl"));
        sat = check_and_cast<SatelliteRouting*>(getParentModule());
        sender = check_and_cast<satellite::PacketSender*>(getParentModule()->getSubmodule("packetHandler"));

        satId = sat->getId();
    }
}

std::pair<int, int> RoutingBase::calculateFirstAndLastSatellite(int srcGs, int dstGs) {
    GroundStationRouting* srcGsInfo = topologyControl->getGroundstationInfo(srcGs);
    GroundStationRouting* dstGsInfo = topologyControl->getGroundstationInfo(dstGs);
    if (!srcGsInfo->isConnectedToAnySat()) {
        error("Error in RoutingBase::calculateFirstAndLastSatellite: srcGsInfo has no satellite connections");
    }
    if (!dstGsInfo->isConnectedToAnySat()) {
        error("Error in RoutingBase::calculateFirstAndLastSatellite: dstGsInfo has no satellite connections");
    }

    int firstSat = -1;
    int lastSat = -1;
    double minDistance = -1;

    EV_DEBUG << "<><><><><><><><>" << endl;
    EV_DEBUG << "Calculate first and last sat. Distances " << srcGs << "->" << dstGs << ":" << endl;

    std::vector<std::vector<int>> costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

    for (int pFirstSat : srcGsInfo->getSatellites()) {
        // get routing table
        core::dspa::DijkstraResultFull result = core::dspa::runDijkstraFull(costMatrix, pFirstSat);

        for (int pLastSat : dstGsInfo->getSatellites()) {
            int distance = result.nodes[pLastSat].distance;
            int glDistance = (int)round(dstGsInfo->getDistance(*topologyControl->getSatellite(pLastSat)));

#ifndef NDEBUG
            auto path = core::dspa::reconstructPath(result, lastSat);
            EV_DEBUG << "Distance(" << pFirstSat << "," << pLastSat << ") = " << distance << " + " << glDistance << "; Route: [" << flora::core::utils::vector::toString(path.begin(), path.end()) << "]" << endl;
#endif

            distance = distance + glDistance;

            if (minDistance == -1 || distance < minDistance) {
                firstSat = pFirstSat;
                lastSat = pLastSat;
                minDistance = distance;
            }
        }
    }

    EV_DEBUG << "Shortest path (" << srcGs << "->" << dstGs << ") found with firstSat (" << firstSat << ") and lastSat (" << lastSat << ")"
             << "| Distance: " << minDistance << "km" << endl;
    EV_DEBUG << "<><><><><><><><>" << endl;

    VALIDATE(firstSat != -1);
    VALIDATE(lastSat != -1);
    VALIDATE(minDistance != -1);

    return std::make_pair(firstSat, lastSat);
}

void RoutingBase::handleMaxHopsReached(inet::Packet* pkt) {
    EV << "Dropping: " << pkt << " has reached max hops." << endl;
    sender->dropPacket(pkt, PacketDropReason::HOP_LIMIT_REACHED, false);
}

int RoutingBase::getGroundlinkIndex(int satelliteId, int groundstationId) {
    std::set<int> gsSatellites = getConnectedSatellites(groundstationId);

    if (flora::core::utils::set::contains(gsSatellites, satelliteId)) {
        return topologyControl->getGroundstationSatConnection(groundstationId, satelliteId).satGateIndex;
    }
    return -1;
}

inet::Packet* RoutingBase::createControlPacketBase(const char* name, int ttl) {
    auto pkt = new Packet(name);

    pkt->addTagIfAbsent<inet::CreationTimeTag>();
    pkt->addTagIfAbsent<inet::QueueingTimeTag>();
    pkt->addTagIfAbsent<inet::ProcessingTimeTag>();
    pkt->addTagIfAbsent<inet::TransmissionTimeTag>();
    pkt->addTagIfAbsent<inet::PropagationTimeTag>();

    // create constellation specific tag, required for hop handling and statistic recording
    auto routingTag = pkt->addTagIfAbsent<routing::CstRoutingTag>();
    routingTag->setType(flora::routing::CstPacketType::CONTROL);
    routingTag->setSrcSat(satId);
    routingTag->setMaxHops(ttl);
    return pkt;
}

std::set<int> const& RoutingBase::getConnectedSatellites(int groundStationId) const {
    if (topologyControl == nullptr) error("Error in RoutingBase::GetGroundStationConnections(): topologyControl is nullptr. Did you call initialize on RoutingBase?");
    return topologyControl->getGroundstationInfo(groundStationId)->getSatellites();
}

}  // namespace routing
}  // namespace flora