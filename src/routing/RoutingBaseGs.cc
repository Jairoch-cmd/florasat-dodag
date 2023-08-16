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

#ifndef NDEBUG
    EV_DEBUG << "<><><><><><><><>" << endl;
    EV_DEBUG << "Calculate first and last sat. Distances " << gsId << "->" << dstGs << ":" << endl;
#endif

    if (costMatrix.empty()) {
        int numSats = topologyControl->getNumberOfSatellites();
        costMatrix = core::dspa::buildShortestPathCostMatrix(numSats, topologyControl->getSatellites());
    }

    // calculate potential first and last sat
    int firstSat = -1;
    int lastSat = -1;
    double cDistance = INT_MAX;

    for (int pFirstSat : gs->getSatellites()) {
        // get routing table
        core::dspa::DijkstraResultFull result = core::dspa::runDijkstraFull(costMatrix, pFirstSat);

        for (int pLastSat : dstGsInfo->getSatellites()) {
            int distance = result.nodes[pLastSat].distance;
            // if there is no way to that satellite
            if (distance == INT_MAX) {
                continue;
            }

            int glDistance = (int)round(dstGsInfo->getDistance(*topologyControl->getSatellite(pLastSat)));

#ifndef NDEBUG
            auto path = core::dspa::reconstructPath(result, lastSat);
            EV_DEBUG << "Distance(" << pFirstSat << "," << pLastSat << ") = " << distance << " + " << glDistance << "; Route: [" << flora::core::utils::vector::toString(path.begin(), path.end()) << "]" << endl;
#endif

            distance = distance + glDistance;

            if (distance < cDistance) {
                firstSat = pFirstSat;
                lastSat = pLastSat;
                cDistance = distance;
            }
        }
    }

#ifndef NDEBUG
    EV_DEBUG << "Shortest path (" << gsId << "->" << dstGs << ") found with firstSat (" << firstSat << ") and lastSat (" << lastSat << ")"
             << "| Distance: " << cDistance << "km" << endl;
    EV_DEBUG << "<><><><><><><><>" << endl;
#endif

    if (firstSat == -1 || lastSat == -1 || cDistance == INT_MAX) {
        throw routing::core::NoSuchRouteException(gsId);
    }

    return std::make_pair(firstSat, lastSat);
}

void RoutingBaseGs::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    costMatrix.clear();
}

}  // namespace routing
}  // namespace flora
