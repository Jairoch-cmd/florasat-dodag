/*
 * RandomRoutingGs.cc
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#include "RandomRoutingGs.h"

namespace flora {
namespace routing {
namespace random {

Define_Module(RandomRoutingGs);

std::pair<int, int> RandomRoutingGs::calculateFirstAndLastSatellite(int dstGs) {
    int numSats = topologyControl->getNumberOfSatellites();
    GroundStationRoutingBase* gsDst = topologyControl->getGroundstationInfo(dstGs);

    if (!gs->isConnectedToAnySat()) {
        error("Error in Routing::calculateFirstAndLastSatellite: srcGsInfo has no satellite connections");
    }
    if (!gsDst->isConnectedToAnySat()) {
        error("Error in Routing::calculateFirstAndLastSatellite: dstGsInfo has no satellite connections");
    }

    // choose random first satellites
    std::set<int> pFirstSatellites = gs->getSatellites();
    int random = intrand(pFirstSatellites.size());
    std::set<int>::iterator it = pFirstSatellites.begin();
    std::advance(it, random);
    ASSERT(it != pFirstSatellites.end());
    int firstSat = *it;

    // choose random last satellite
    std::set<int> pLastSatellites = gsDst->getSatellites();
    int random2 = intrand(pLastSatellites.size());
    std::set<int>::iterator it2 = pLastSatellites.begin();
    std::advance(it2, random2);
    ASSERT(it2 != pLastSatellites.end());
    int lastSat = *it2;

    return std::make_pair(firstSat, lastSat);
}

}  // namespace random
}  // namespace routing
}  // namespace flora