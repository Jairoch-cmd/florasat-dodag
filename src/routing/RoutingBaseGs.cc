/*
 * RoutingBaseGs.cc
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#include "RoutingBaseGs.h"

namespace flora {
namespace routing {

Define_Module(RoutingBaseGs);

void RoutingBaseGs::initialize(int stage) {
    if (stage == inet::INITSTAGE_LOCAL) {
        topologyControl = check_and_cast<topologycontrol::TopologyControlBase*>(getSystemModule()->getSubmodule("topologyControl"));
        gs = check_and_cast<ground::GroundStationRoutingBase*>(getParentModule());

        gsId = gs->getIndex();
    }
}

std::pair<int, int> RoutingBaseGs::calculateFirstAndLastSatellite(int dstGs) {
    GroundStationRoutingBase* dstGsInfo = topologyControl->getGroundstationInfo(dstGs);
    if (!gs->isConnectedToAnySat()) {
        error("Error in RoutingBase::calculateFirstAndLastSatellite: srcGsInfo has no satellite connections");
    }
    if (!dstGsInfo->isConnectedToAnySat()) {
        error("Error in RoutingBase::calculateFirstAndLastSatellite: dstGsInfo has no satellite connections");
    }

    int firstSat = -1;
    int lastSat = -1;
    double minDistance = -1;

    EV_DEBUG << "<><><><><><><><>" << endl;
    EV_DEBUG << "Calculate first and last sat. Distances " << gsId << "->" << dstGs << ":" << endl;

    std::vector<std::vector<int>> costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

    for (int pFirstSat : gs->getSatellites()) {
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

    EV_DEBUG << "Shortest path (" << gsId << "->" << dstGs << ") found with firstSat (" << firstSat << ") and lastSat (" << lastSat << ")"
             << "| Distance: " << minDistance << "km" << endl;
    EV_DEBUG << "<><><><><><><><>" << endl;

    ASSERT(firstSat != -1);
    ASSERT(lastSat != -1);
    ASSERT(minDistance != -1);

    return std::make_pair(firstSat, lastSat);
}

}  // namespace routing
}  // namespace flora
