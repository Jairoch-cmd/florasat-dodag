/*
 * DiscoRoutingGs.cc
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#include "DiscoRoutingGs.h"

namespace flora {
namespace routing {
namespace disco {

Define_Module(DiscoRoutingGs);

std::pair<int, int> DiscoRoutingGs::calculateFirstAndLastSatellite(int dstGs) {
    Enter_Method("calculateFirstAndLastSatellite");
    GroundStationRoutingBase* dstGsInfo = topologyControl->getGroundstationInfo(dstGs);

    if (!gs->isConnectedToAnySat()) {
        error("Error in Routing::calculateFirstAndLastSatellite: srcGsInfo has no satellite connections");
    }
    if (!dstGsInfo->isConnectedToAnySat()) {
        error("Error in Routing::calculateFirstAndLastSatellite: dstGsInfo has no satellite connections");
    }

#ifndef NDEBUG
    EV_DEBUG << "<><><><><><><><>" << endl;
    EV_DEBUG << "Calculate first and last sat. Distances " << gsId << "->" << dstGs << ":" << endl;
#endif

    int cHops = INT_MAX;

    double raanDelta = topologyControl->getRaanDelta();
    double phaseDiff = topologyControl->getPhaseDiff();
    double phaseOffset = topologyControl->getPhaseOffset();

    std::set<std::pair<int, int>> nearest;

    for (int pFirstSat : gs->getSatellites()) {
        // get state of pSrcSat
        SatelliteRoutingBase* pSrcSat = topologyControl->getSatellite(pFirstSat);
        double firstMnAnomaly = pSrcSat->getMnAnomaly();
        double firstRaan = pSrcSat->getRAAN();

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

        for (int pLastSat : stillConnectedSats) {
            // get state of pDstSat
            SatelliteRoutingBase* pDstSat = topologyControl->getSatellite(pLastSat);
            double lastMnAnomaly = pDstSat->getMnAnomaly();
            double lastRaan = pDstSat->getRAAN();

            // calculate hops between pSrcSat and pDstSat
            int hops = core::minHops(firstMnAnomaly, firstRaan, lastMnAnomaly, lastRaan, raanDelta, phaseDiff, phaseOffset).minHops;

#ifndef NDEBUG
            EV_DEBUG << "Distance(" << pFirstSat << "," << pLastSat << ") = " << hops << endl;
#endif

            // compare if is closer in terms of hops
            if (hops < cHops) {
                nearest.clear();
                nearest.emplace(std::make_pair(pFirstSat, pLastSat));
                cHops = hops;
            } else if (hops == cHops) {
                nearest.emplace(std::make_pair(pFirstSat, pLastSat));
            }
        }
    }

    if (nearest.size() == 0) {
        throw routing::core::NoSuchRouteException(gsId);
    }

    // select random pair from set
    int numberNearestPairs = nearest.size();
    int index = intuniform(0, numberNearestPairs - 1);
    std::set<std::pair<int, int>>::iterator iter = nearest.begin();
    std::advance(iter, index);

    int src = (*iter).first;
    int dst = (*iter).second;

#ifndef NDEBUG
    ASSERT(iter->first != -1);
    ASSERT(iter->second != -1);
    EV_DEBUG << "Shortest path (" << gsId << "->" << dstGs << ") found with firstSat (" << iter->first << ") and lastSat (" << iter->second << ")"
             << "| Distance: " << cHops << " hops" << endl;
    EV_DEBUG << "<><><><><><><><>" << endl;
#endif

    return *iter;
}

}  // namespace disco
}  // namespace routing
}  // namespace flora