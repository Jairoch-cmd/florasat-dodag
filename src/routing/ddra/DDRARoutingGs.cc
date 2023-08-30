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
    applyDynamicRoutes();
    recalculateRoutes();
}

void DDRARoutingGs::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    failedLinks.clear();
    costMatrix.clear();
    applyDynamicRoutes();
    recalculateRoutes();
}

std::pair<int, int> DDRARoutingGs::calculateFirstAndLastSatellite(int dstGs) {
    return getHop(dstGs);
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

void DDRARoutingGs::recalculateRoutes() {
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
            if (flora::core::utils::set::contains(congestedSats, pFirstSat)) continue;
            auto pLastSats = dstGsInfo->getSatellites();
            core::dspa::DijkstraResultEarlyAbort result = core::dspa::runDijkstraEarlyAbort(costMatrix, pFirstSat, pLastSats);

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