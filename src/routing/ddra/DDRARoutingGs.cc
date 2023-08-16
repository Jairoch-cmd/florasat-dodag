/*
 * DDRARoutingGs.cc
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#include "DDRARoutingGs.h"

namespace flora {
namespace routing {
namespace ddra {

Define_Module(DDRARoutingGs);

void DDRARoutingGs::initialize(int stage) {
    ClockUserModuleMixin::initialize(stage);
    if (stage == inet::INITSTAGE_LOCAL) {
        timeSliceInterval = par("timeSliceLength").doubleValue();
        timeSliceTimer = new ClockEvent("TimeSliceTimer");
        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    }
}

void DDRARoutingGs::handlePacket(inet::Packet* pkt) {
    auto header = pkt->peekAtFront<DDRARoutingHeader>();
    int srcSat = header->getSrcSat();

    if (header->getType() == PacketType::CONGESTED) {
        // update state of satellite
        congestedSats.emplace(srcSat);

#ifndef NDEBUG
        EV_DEBUG << "GS " << gsId << " received congested notification from " << srcSat << endl;
        EV_DEBUG << " -> " << gsId << "'s known congested sats: " << flora::core::utils::set::toString(congestedSats.begin(), congestedSats.end()) << endl;
#endif

    } else if (header->getType() == PacketType::FAILURE) {
        int targetSat = header->getFailureTarget();
        ASSERT(targetSat != -1);

#ifndef NDEBUG
        EV_DEBUG << "GS " << gsId << " received that " << srcSat << " has no longer a connection to " << targetSat << endl;
#endif
        FailedLink fLink = createFailedLink(srcSat, targetSat);
        failedLinks.emplace_back(fLink);
    } else {
        error("Unexpected type");
    }
    applyDynamicRoutes();
}

void DDRARoutingGs::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    costMatrix.clear();
}

void DDRARoutingGs::handleMessage(cMessage* msg) {
    if (msg == timeSliceTimer) {
        congestedSats.clear();
        failedLinks.clear();
        costMatrix.clear();
        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    } else {
        error("DDRARouting::handleMessage(): Unexpected events.");
    }
}

std::pair<int, int> DDRARoutingGs::calculateFirstAndLastSatellite(int dstGs) {
    GroundStationRoutingBase* dstGsInfo = topologyControl->getGroundstationInfo(dstGs);

#ifndef NDEBUG
    EV_DEBUG << "<><><><><><><><>" << endl;
    EV_DEBUG << "Calculate first and last sat. Distances " << gsId << "->" << dstGs << ":" << endl;
#endif

    applyDynamicRoutes();

    // calculate potential first and last sat
    int firstSat = -1;
    int lastSat = -1;
    double cDistance = INT_MAX;

    for (int pFirstSat : gs->getSatellites()) {
        if (flora::core::utils::set::contains(congestedSats, pFirstSat)) {
            continue;
        }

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

void DDRARoutingGs::applyDynamicRoutes() {
    int numSats = topologyControl->getNumberOfSatellites();
    if (costMatrix.empty()) {
        costMatrix = core::dspa::buildShortestPathCostMatrix(numSats, topologyControl->getSatellites());
    }
    // apply known link failures
    for (auto it = failedLinks.begin(); it != failedLinks.end(); it++) {
        costMatrix[it->srcSat][it->dstSat] = INT_MAX;
    }

    // apply congested sats
    for (auto it = congestedSats.begin(); it != congestedSats.end(); it++) {
        for (size_t i = 0; i < numSats; i++) {
            costMatrix[i][*it] = INT_MAX;
        }
    }
}

}  // namespace ddra
}  // namespace routing
}  // namespace flora