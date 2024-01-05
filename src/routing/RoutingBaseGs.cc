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
    return getHop(dstGs);
}

void RoutingBaseGs::handleTopologyChange(bool topologyChanges) {
    Enter_Method("handleTopologyChange");

    if (topologyChanges) {
        recalculateRoutes();
    }
}

void RoutingBaseGs::recalculateRoutes() {
    int numSats = topologyControl->getNumberOfSatellites();
    std::vector<std::vector<int>> costMatrix = core::dspa::buildShortestPathCostMatrix(numSats, topologyControl->getSatellites());
    clearRoutes();
    int numGs = topologyControl->getNumberOfGroundstations();
    for (size_t dstGs = 0; dstGs < numGs; dstGs++) {
        if (dstGs == gsId) continue;  // is this gs
        EV_DEBUG << "<><><><><><><><>" << endl;
        EV_DEBUG << "Calculate first and last sat. Distances " << gsId << "->" << dstGs << ":" << endl;

        GroundStationRoutingBase* dstGsInfo = topologyControl->getGroundstationInfo(dstGs);
        // calculate potential first and last sat
        int firstSat = -1;
        int lastSat = -1;
        double cDistance = INT_MAX;

        for (int pFirstSat : gs->getSatellites()) {
            auto pLastSats = dstGsInfo->getSatellites();
            std::set<int> stillConnectedSats;
            simtime_t maxPacketDelay = SimTime(200, SimTimeUnit::SIMTIME_MS);
            for (int pLastSat : pLastSats) {
                if (!topologyControl->isStillConnectedAt(dstGs, pLastSat, maxPacketDelay)) {
                    // is no longer connected to gs
                    EV_DEBUG << "Route will not be valid for the next 200ms" << endl;
                    continue;
                } else {
                    stillConnectedSats.insert(pLastSat);
                }
            }

            // if there is no sat, check future sats
            if (stillConnectedSats.size() == 0) {
                EV_DEBUG << "No current found satellite is available as last sat, compute another" << endl;
                simtime_t avgReceptionTime = SimTime(50, SimTimeUnit::SIMTIME_MS);
                for (size_t pSat = 0; pSat < topologyControl->getNumberOfSatellites(); pSat++) {
                    if (topologyControl->isStillConnectedAt(dstGs, pSat, avgReceptionTime)) {
                        stillConnectedSats.insert(pSat);
                    }
                }
                if (stillConnectedSats.size() == 0) continue;  // still none found, unreachable
            }

            core::dspa::DijkstraResultEarlyAbort result = core::dspa::runDijkstraEarlyAbort(costMatrix, pFirstSat, stillConnectedSats);

            int distance = result.nodes[result.dst].distance;

            EV_DEBUG << "Distance between " << pFirstSat << "->" << result.dst << ": " << distance << endl;

            if (distance < cDistance) {
                firstSat = pFirstSat;
                lastSat = result.dst;
                cDistance = distance;
                EV_DEBUG << "Set as new shortest path" << endl;
            }
        }
        if (firstSat != -1 && lastSat != -1) {
            setRoute(dstGs, firstSat, lastSat);
        }
    }
}

}  // namespace routing
}  // namespace flora
