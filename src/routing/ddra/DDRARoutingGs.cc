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
    RoutingBaseGs::initialize(stage);
}

void DDRARoutingGs::prepareSendPacket(inet::Packet* pkt, int firstSat, int lastSat, int dstGs) {
    auto header = makeShared<DDRARoutingHeader>();
    header->setSrcSat(firstSat);
    header->setDstSat(lastSat);
    header->setSrcGs(gsId);
    header->setDstGs(dstGs);
    header->setType(PacketType::NORMAL);
    header->setFailureTarget(-1);
    header->setChunkLength(B(20));
    pkt->insertAtFront(header);
}

void DDRARoutingGs::receivePacket(inet::Packet* pkt) {
    pkt->removeAtFront<DDRARoutingHeader>();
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
    } else if (header->getType() == PacketType::UNCONGESTED) {
        congestedSats.erase(srcSat);

#ifndef NDEBUG
        EV_DEBUG << "GS " << gsId << " received uncongested notification from " << srcSat << endl;
        EV_DEBUG << " -> " << gsId << "'s known congested sats: " << flora::core::utils::set::toString(congestedSats.begin(), congestedSats.end()) << endl;
#endif
    } else {
        error("Unexpected type");
    }
    recalculateRoutes();
}

void DDRARoutingGs::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    failedLinks.clear();
    recalculateRoutes();
}

std::pair<int, int> DDRARoutingGs::calculateFirstAndLastSatellite(int dstGs) {
    return getHop(dstGs);
}

void DDRARoutingGs::recalculateRoutes() {
    int numSats = topologyControl->getNumberOfSatellites();
    std::vector<std::vector<int>> costMatrix = core::dspa::buildShortestPathCostMatrix(numSats, topologyControl->getSatellites());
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
            if (flora::core::utils::set::contains(congestedSats, pFirstSat)) continue;  // congested sat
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
        ASSERT(firstSat != -1 && lastSat != -1);
        setRoute(dstGs, firstSat, lastSat);
    }
}

}  // namespace ddra
}  // namespace routing
}  // namespace flora