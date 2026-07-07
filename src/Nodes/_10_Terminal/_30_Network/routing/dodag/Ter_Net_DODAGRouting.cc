/*
 * Ter_Net_DODAGRouting.cc
 *
 *  Created on: Jun 23, 2026
 *      Author: Jairo Chacana
 *
 *  Terminal/Ground Station routing module implementing the proposed
 *  DODAG-based routing algorithm. This module is responsible for
 *  selecting visible satellites, computing candidate routes,
 *  building DODAGs and preparing packet replication.
 */

#include "Ter_Net_DODAGRouting.h"
#include <algorithm>


using namespace routing::dodag;
using namespace ddra;



namespace routing {

Define_Module(Ter_Net_DODAGRouting);

void Ter_Net_DODAGRouting::initialize(int stage) {
    Ter_Base_Routing::initialize(stage);

    EV << "******** DODAG initialize stage = "
       << stage
       << " id = "
       << id
       << endl;
}

// Recompute routing information whenever the constellation topology changes.
void Ter_Net_DODAGRouting::handleTopologyChange(bool topologyChanges) {
    if (topologyChanges || !failedLinks.empty()) {
        costMatrix = ((topologycontrol::ConstellationTopologyControl*)topologyControl)->getCostMatrix();
        failedLinks.clear();

        recalculateRoutes();
        recalculateRoutesDevices();
    }
}

void Ter_Net_DODAGRouting::handleTopologyChangeDevices(bool topologyChanges) {
    if (topologyChanges || !failedLinks.empty()) {
        costMatrix = ((topologycontrol::ConstellationTopologyControl*)topologyControl)->getCostMatrix();
        failedLinks.clear();

        recalculateRoutes();
        recalculateRoutesDevices();
    }
}


// Create the routing header used by the DODAG forwarding process.
void Ter_Net_DODAGRouting::prepareSendPacket(inet::Packet* pkt, int firstSat, int lastSat, int dstGs) {
    auto header = makeShared<DDRARoutingHeader>();

    header->setSrcSat(firstSat);
    header->setDstSat(lastSat);
    header->setSrcGs(id);

    if (dstGs < 0) {
        header->setDstGs(getClosestDstId(0));
    } else {
        header->setDstGs(dstGs);
    }

    header->setType(PacketType::NORMAL);
    header->setFailureTarget(-1);
    header->setChunkLength(B(20));

    pkt->insertAtFront(header);
}

void Ter_Net_DODAGRouting::receivePacket(inet::Packet* pkt) {
    EV << "Ter_Net_DODAGRouting::receivePacket" << endl;
    pkt->removeAtFront<DDRARoutingHeader>();
}

void Ter_Net_DODAGRouting::handlePacket(inet::Packet* pkt) {
    EV << "Ter_Net_DODAGRouting::handlePacket" << endl;

    auto header = pkt->peekAtFront<DDRARoutingHeader>();
    int srcSat = header->getSrcSat();

    if (header->getType() == PacketType::CONGESTED) {

#ifndef NDEBUG
        EV_DEBUG << "GS " << id << " received congested notification from " << srcSat << endl;
#endif

    } else if (header->getType() == PacketType::FAILURE) {
        int targetSat = header->getFailureTarget();
        ASSERT(targetSat != -1);

#ifndef NDEBUG
        EV_DEBUG << "GS " << id << " received that " << srcSat
                 << " has no longer a connection to " << targetSat << endl;
#endif

        FailedLink fLink = createFailedLink(srcSat, targetSat);
        failedLinks.emplace_back(fLink);

    } else if (header->getType() == PacketType::UNCONGESTED) {
        congestedSats.erase(srcSat);

#ifndef NDEBUG
        EV_DEBUG << "GS " << id << " received uncongested notification from " << srcSat << endl;
#endif

    } else if (header->getType() == PacketType::NORMAL) {

#ifndef NDEBUG
        EV_DEBUG << "GS " << id << " received normal notification from " << srcSat << endl;
#endif

    } else {
        error("Unexpected packet type");
    }

    recalculateRoutes();
}



// Main routing procedure executed after every topology update.
// It selects visible satellites, computes candidate routes,
// chooses independent DODAG roots and builds one DODAG per route.
void Ter_Net_DODAGRouting::recalculateRoutes() {
    EV << "Ter_Net_DODAGRouting::recalculateRoutes()" << endl;

    clearRoutesGS();
    candidateRoutes.clear();
    visibleSatellites.clear();

    const std::set<int>& currentVisibleSatellites =
        isTerminal ? ld->getSatellites() : gs->getSatellites();


    // Store all satellites currently visible from this terminal.
    for (int sat : currentVisibleSatellites) {
        visibleSatellites.push_back(sat);
    }

    EV << "==================================" << endl;
    EV << "[DODAG REPLICATION] Visible satellites for node " << id << endl;

    for (int sat : visibleSatellites) {
        EV << "[DODAG REPLICATION] visible sat = " << sat << endl;
    }

    EV << "==================================" << endl;

    int numGs = topologyControl->getNumberOfGroundstations();

    EV << "numGs: " << numGs << endl;
    EV << "id: " << id << endl;

    int bestGs = -1;
    int bestRootSat = -1;
    double bestDistance = INT_MAX;


    // Evaluate every reachable Ground Station and compute candidate routes.
    for (size_t dstGs = 0; dstGs < numGs; dstGs++) {
        if (!isTerminal) {
            if (dstGs == id) continue;
        }

        EV_DEBUG << "Calculate route " << id << " -> " << dstGs << endl;

        Sta* dstGsInfo = topologyControl->getGroundstationInfo(dstGs);

        int firstSat = -1;
        int lastSat = -1;
        double cDistance = INT_MAX;

        const std::set<int>& total_satellites_ref =
            isTerminal ? ld->getSatellites() : gs->getSatellites();

        for (int pFirstSat : total_satellites_ref) {
            if (base::set::contains(congestedSats, pFirstSat)) continue;

            auto pLastSats = dstGsInfo->getSatellites();
            std::set<int> stillConnectedSats;

            simtime_t maxPacketDelay = SimTime(200, SimTimeUnit::SIMTIME_MS);

            for (int pLastSat : pLastSats) {
                if (!topologyControl->isStillConnectedAt(dstGs, pLastSat, maxPacketDelay)) {
                    continue;
                } else {
                    stillConnectedSats.insert(pLastSat);
                }
            }

            if (stillConnectedSats.size() == 0) {
                simtime_t avgReceptionTime = SimTime(50, SimTimeUnit::SIMTIME_MS);

                for (size_t pSat = 0; pSat < topologyControl->getNumberOfSatellites(); pSat++) {
                    if (topologyControl->isStillConnectedAt(dstGs, pSat, avgReceptionTime)) {
                        stillConnectedSats.insert(pSat);
                    }
                }

                if (stillConnectedSats.size() == 0) continue;
            }


            core::dspa::DijkstraResultEarlyAbort result =

                    // Compute the minimum-cost path from the visible satellite
                    // to any satellite connected to the evaluated Ground Station.
                core::dspa::runDijkstraEarlyAbort(costMatrix, pFirstSat, stillConnectedSats);

            int distance = result.nodes[result.dst].distance;

            if (distance == INT_MAX) {
                continue;
            }

            setAllRoutes(dstGs, pFirstSat, result.dst);

            DodagCandidateRoute candidate;
            candidate.firstSat = pFirstSat;
            candidate.lastSat = result.dst;
            candidate.dstGs = dstGs;
            candidate.distance = distance;

            candidateRoutes.push_back(candidate);

            if (distance < cDistance) {
                firstSat = pFirstSat;
                lastSat = result.dst;
                cDistance = distance;
            }
        }

        if (firstSat != -1 && lastSat != -1) {

            setRoute(dstGs, firstSat, lastSat);
            setDistance(dstGs, cDistance, 0);

            if (cDistance < bestDistance) {
                bestDistance = cDistance;
                bestGs = dstGs;
                bestRootSat = lastSat;
            }
        }
    }

    // Sort candidate routes by increasing path cost.
    std::sort(candidateRoutes.begin(), candidateRoutes.end(),
        [](const DodagCandidateRoute& a, const DodagCandidateRoute& b) {
            return a.distance < b.distance;
        }
    );

    EV << "==================================" << endl;
    EV << "[DODAG] Candidate routes ordered by cost" << endl;

    for (size_t i = 0; i < candidateRoutes.size(); i++) {
        EV << "[DODAG] #" << i + 1
           << " dstGs = " << candidateRoutes[i].dstGs
           << ", firstSat = " << candidateRoutes[i].firstSat
           << ", root/lastSat = " << candidateRoutes[i].lastSat
           << ", cost = " << candidateRoutes[i].distance
           << endl;
    }

    EV << "==================================" << endl;
    EV << "[DODAG] Routes selected for replication" << endl;

    selectedReplicationRoutes.clear();

    // Select one independent DODAG route for each visible satellite.
    for (int visibleSat : visibleSatellites) {

        DodagCandidateRoute bestRoute;
        bool foundRoute = false;

        for (const auto& r : candidateRoutes) {

            if (r.firstSat != visibleSat) {
                continue;
            }

            if (r.lastSat != visibleSat) {
                continue;
            }

            if (!foundRoute || r.distance < bestRoute.distance) {
                bestRoute = r;
                foundRoute = true;
            }
        }

        if (foundRoute) {
            selectedReplicationRoutes.push_back(bestRoute);

            EV << "[DODAG] copy "
               << selectedReplicationRoutes.size() - 1
               << " -> firstSat = " << bestRoute.firstSat
               << ", root/lastSat = " << bestRoute.lastSat
               << ", dstGs = " << bestRoute.dstGs
               << ", cost = " << bestRoute.distance
               << endl;
        } else {
            EV << "[DODAG] visible sat " << visibleSat
               << " cannot be used as independent DODAG root at this topology instant"
               << endl;
        }
    }

    EV << "[DODAG] Total selected routes = "
       << selectedReplicationRoutes.size()
       << endl;

    EV << "==================================" << endl;

    if (!selectedReplicationRoutes.empty()) {

        EV << "==================================" << endl;
        EV << "[DODAG] Building one DODAG per selected route" << endl;

        for (const auto& route : selectedReplicationRoutes) {

            selectedGroundStation = route.dstGs;
            rootSatellite = route.lastSat;

            EV << "[DODAG] Build DODAG for copy"
               << " firstSat = " << route.firstSat
               << ", rootSat = " << route.lastSat
               << ", dstGs = " << route.dstGs
               << ", cost = " << route.distance
               << endl;

            buildDodag(route.lastSat);
        }

        EV << "==================================" << endl;
    }
}


// Compute routing tables used for terminal-to-terminal communications.
void Ter_Net_DODAGRouting::recalculateRoutesDevices() {
    EV << "Ter_Net_DODAGRouting::recalculateRoutesDevices()" << endl;

    clearRoutesDevices();

    int numDevices = topologyControl->getNumberOfDevices();

    EV << "numDevices: " << numDevices << endl;
    EV << "id: " << id << endl;



    for (size_t dstDev = 0; dstDev < numDevices; dstDev++) {
        if (isTerminal) {
            if (dstDev == id) continue;
        }

        Ter* deviceDstInfo = topologyControl->getDeviceInfo(dstDev);

        int firstSat = -1;
        int lastSat = -1;
        double cDistance = INT_MAX;

        const std::set<int>& total_satellites_ref =
            isTerminal ? ld->getSatellites() : gs->getSatellites();

        for (int pFirstSat : total_satellites_ref) {
            if (base::set::contains(congestedSats, pFirstSat)) continue;

            auto pLastSats = deviceDstInfo->getSatellites();
            std::set<int> stillConnectedSats;

            simtime_t maxPacketDelay = SimTime(200, SimTimeUnit::SIMTIME_MS);

            for (int pLastSat : pLastSats) {
                if (!topologyControl->isStillConnectedAt(dstDev, pLastSat, maxPacketDelay, false)) {
                    continue;
                } else {
                    stillConnectedSats.insert(pLastSat);
                }
            }

            if (stillConnectedSats.size() == 0) {
                simtime_t avgReceptionTime = SimTime(50, SimTimeUnit::SIMTIME_MS);

                for (size_t pSat = 0; pSat < topologyControl->getNumberOfSatellites(); pSat++) {
                    if (topologyControl->isStillConnectedAt(dstDev, pSat, avgReceptionTime, false)) {
                        stillConnectedSats.insert(pSat);
                    }
                }

                if (stillConnectedSats.size() == 0) continue;
            }

            core::dspa::DijkstraResultEarlyAbort result =
                core::dspa::runDijkstraEarlyAbort(costMatrix, pFirstSat, stillConnectedSats);

            int distance = result.nodes[result.dst].distance;

            if (distance < cDistance) {
                firstSat = pFirstSat;
                lastSat = result.dst;
                cDistance = distance;
            }
        }

        if (firstSat != -1 && lastSat != -1) {
            setRoute(dstDev, firstSat, lastSat, false);
            setDistance(dstDev, cDistance, 1);
        }
    }
}



// Build the DODAG rooted at the selected satellite.
// Dijkstra is executed once and the resulting shortest-path tree
// is converted into parent/rank information.
void Ter_Net_DODAGRouting::buildDodag(int rootSat) {
    EV << "Ter_Net_DODAGRouting::buildDodag() rootSat = " << rootSat << endl;

    int numSats = topologyControl->getNumberOfSatellites();

    dodagParent.assign(numSats, -1);
    dodagRank.assign(numSats, INT_MAX);

    rootSatellite = rootSat;

    core::dspa::DijkstraResultFull result =
        core::dspa::runDijkstraFull(costMatrix, rootSatellite);

    for (int sat = 0; sat < numSats; sat++) {
        dodagRank[sat] = result.nodes[sat].distance;

        if (sat == rootSatellite) {
            dodagParent[sat] = -1;
            EV << "[DODAG] sat " << sat << " is ROOT, rank = 0" << endl;
            continue;
        }

        if (result.nodes[sat].distance == INT_MAX) {
            dodagParent[sat] = -1;
            EV << "[DODAG] sat " << sat << " unreachable from root" << endl;
            continue;
        }

        // Reconstruct the shortest path and store the parent of each node.
        std::vector<int> path = core::dspa::reconstructPath(result, sat);

        if (path.size() >= 2) {
            dodagParent[sat] = path[path.size() - 2];
            EV << "[DODAG] sat " << sat
               << " parent = " << dodagParent[sat]
               << ", rank = " << dodagRank[sat] << endl;
        }
    }
}

const std::vector<DodagCandidateRoute>& Ter_Net_DODAGRouting::getSelectedReplicationRoutes() const {
    return selectedReplicationRoutes;
}
}
