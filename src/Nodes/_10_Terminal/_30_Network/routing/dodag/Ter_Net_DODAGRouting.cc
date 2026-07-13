/*
 * Ter_Net_DODAGRouting.cc
 *
 *  Created on: Jun 23, 2026
 *      Author: Jairo Chacana
 *
 *  Terminal/Ground Station routing module for the proposed
 *  DODAG-based routing algorithm.
 *
 *  In the new architecture, the terminal does not select a
 *  Ground Station, calculate routes, execute Dijkstra or build
 *  DODAGs. Its routing information is limited to the satellites
 *  currently visible from its position.
 *
 *  DODAG construction is performed centrally by
 *  ConstellationTopologyControl. Satellites only consult the
 *  resulting global parent and rank tables.
 */

#include "Ter_Net_DODAGRouting.h"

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

/*
 * Whenever the constellation topology changes, the terminal only
 * refreshes the list of satellites visible from its position.
 *
 * The terminal does not read the cost matrix, execute Dijkstra,
 * select a Ground Station or construct a DODAG.
 */
void Ter_Net_DODAGRouting::handleTopologyChange(
    bool topologyChanges
) {
    if (!topologyChanges &&
        failedLinks.empty()) {

        return;
    }

    EV << "Ter_Net_DODAGRouting::handleTopologyChange()"
       << " nodeId = "
       << id
       << endl;

    failedLinks.clear();

    /*
     * Only refresh the satellites currently visible from this node.
     */
    recalculateRoutes();
}

/*
 * Device topology changes use the same behavior.
 *
 * The terminal only updates its visible satellites. It no longer
 * calculates routes toward other terminals.
 */
void Ter_Net_DODAGRouting::handleTopologyChangeDevices(
    bool topologyChanges
) {
    if (!topologyChanges &&
        failedLinks.empty()) {

        return;
    }

    EV << "Ter_Net_DODAGRouting::handleTopologyChangeDevices()"
       << " nodeId = "
       << id
       << endl;

    failedLinks.clear();

    /*
     * Only refresh the satellites currently visible from this node.
     */
    recalculateRoutes();
}

void Ter_Net_DODAGRouting::prepareSendPacket(
    inet::Packet *pkt,
    int firstSat,
    int lastSat,
    int dstGs
) {
    auto header =
        makeShared<DDRARoutingHeader>();

    /*
     * Satellite that initially receives this packet copy.
     */
    header->setSrcSat(firstSat);
    header->setDstSat(lastSat);
    header->setSrcGs(id);
    header->setDstGs(dstGs);

    header->setType(PacketType::NORMAL);
    header->setFailureTarget(-1);

    /*
     * The packet copy has not crossed any inter-satellite link yet.
     */
    header->setIslHopCount(0);

    /*
     * Update the serialized header length.
     */
    header->setChunkLength(B(24));

    pkt->insertAtFront(header);
}

void Ter_Net_DODAGRouting::receivePacket(
    inet::Packet *pkt
) {
    EV << "Ter_Net_DODAGRouting::receivePacket"
       << endl;

    pkt->removeAtFront<DDRARoutingHeader>();
}

void Ter_Net_DODAGRouting::handlePacket(
    inet::Packet *pkt
) {
    EV << "Ter_Net_DODAGRouting::handlePacket"
       << endl;

    auto header =
        pkt->peekAtFront<DDRARoutingHeader>();

    int srcSat =
        header->getSrcSat();

    if (header->getType() == PacketType::CONGESTED) {

#ifndef NDEBUG
        EV_DEBUG << "Node "
                 << id
                 << " received congested notification from sat "
                 << srcSat
                 << endl;
#endif

    } else if (
        header->getType() == PacketType::FAILURE
    ) {
        int targetSat =
            header->getFailureTarget();

        ASSERT(targetSat != -1);

#ifndef NDEBUG
        EV_DEBUG << "Node "
                 << id
                 << " received that sat "
                 << srcSat
                 << " no longer has a connection to sat "
                 << targetSat
                 << endl;
#endif

        FailedLink failedLink =
            createFailedLink(
                srcSat,
                targetSat
            );

        failedLinks.emplace_back(
            failedLink
        );

    } else if (
        header->getType() == PacketType::UNCONGESTED
    ) {
        congestedSats.erase(
            srcSat
        );

#ifndef NDEBUG
        EV_DEBUG << "Node "
                 << id
                 << " received uncongested notification from sat "
                 << srcSat
                 << endl;
#endif

    } else if (
        header->getType() == PacketType::NORMAL
    ) {

#ifndef NDEBUG
        EV_DEBUG << "Node "
                 << id
                 << " processing NORMAL packet toward initial sat "
                 << srcSat
                 << endl;
#endif

    } else {
        error(
            "Unexpected packet type in "
            "Ter_Net_DODAGRouting::handlePacket()"
        );
    }

    /*
     * Do not call recalculateRoutes() here.
     *
     * visibleSatellites is refreshed only after a topology change.
     * Recalculating it for every replicated packet would repeat the
     * same operation once for every copy.
     */
}

/*
 * Update the satellites currently visible from this terminal or
 * Ground Station.
 *
 * This is the only routing information maintained by this module
 * in the new DODAG architecture.
 */
void Ter_Net_DODAGRouting::recalculateRoutes() {
    EV << "Ter_Net_DODAGRouting::recalculateRoutes()"
       << endl;

    const std::set<int>& currentVisibleSatellites =
        isTerminal
            ? ld->getSatellites()
            : gs->getSatellites();

    visibleSatellites.assign(
        currentVisibleSatellites.begin(),
        currentVisibleSatellites.end()
    );

    EV << "=================================="
       << endl;

    EV << "[DODAG REPLICATION] Visible satellites for node "
       << id
       << endl;

    for (int visibleSatId : visibleSatellites) {
        EV << "[DODAG REPLICATION] visible sat = "
           << visibleSatId
           << endl;
    }

    EV << "[DODAG REPLICATION] Total visible satellites = "
       << visibleSatellites.size()
       << endl;

    EV << "=================================="
       << endl;
}

/*
 * LEGACY FUNCTION
 *
 * This method belongs to the previous terminal-oriented routing
 * implementation.
 *
 * It is intentionally no longer called from handleTopologyChange()
 * or handleTopologyChangeDevices().
 *
 * It will be removed after validating that the new architecture
 * compiles and runs correctly.
 */
void Ter_Net_DODAGRouting::recalculateRoutesDevices() {
    EV << "Ter_Net_DODAGRouting::recalculateRoutesDevices()"
       << endl;

    clearRoutesDevices();

    int numDevices =
        topologyControl->getNumberOfDevices();

    EV << "numDevices: "
       << numDevices
       << endl;

    EV << "id: "
       << id
       << endl;

    for (
        int dstDev = 0;
        dstDev < numDevices;
        dstDev++
    ) {
        if (isTerminal &&
            dstDev == id) {

            continue;
        }

        Ter *deviceDstInfo =
            topologyControl->getDeviceInfo(
                dstDev
            );

        if (deviceDstInfo == nullptr) {
            continue;
        }

        int firstSat = -1;
        int lastSat = -1;

        double currentDistance =
            INT_MAX;

        const std::set<int>& availableSatellites =
            isTerminal
                ? ld->getSatellites()
                : gs->getSatellites();

        for (
            int possibleFirstSat :
            availableSatellites
        ) {
            if (
                base::set::contains(
                    congestedSats,
                    possibleFirstSat
                )
            ) {
                continue;
            }

            const std::set<int>& possibleLastSats =
                deviceDstInfo->getSatellites();

            std::set<int> stillConnectedSats;

            simtime_t maxPacketDelay =
                SimTime(
                    200,
                    SimTimeUnit::SIMTIME_MS
                );

            for (
                int possibleLastSat :
                possibleLastSats
            ) {
                bool stillConnected =
                    topologyControl->isStillConnectedAt(
                        dstDev,
                        possibleLastSat,
                        maxPacketDelay,
                        false
                    );

                if (stillConnected) {
                    stillConnectedSats.insert(
                        possibleLastSat
                    );
                }
            }

            if (stillConnectedSats.empty()) {
                simtime_t averageReceptionTime =
                    SimTime(
                        50,
                        SimTimeUnit::SIMTIME_MS
                    );

                int numberOfSatellites =
                    topologyControl
                        ->getNumberOfSatellites();

                for (
                    int possibleLastSat = 0;
                    possibleLastSat <
                        numberOfSatellites;
                    possibleLastSat++
                ) {
                    bool stillConnected =
                        topologyControl
                            ->isStillConnectedAt(
                                dstDev,
                                possibleLastSat,
                                averageReceptionTime,
                                false
                            );

                    if (stillConnected) {
                        stillConnectedSats.insert(
                            possibleLastSat
                        );
                    }
                }

                if (stillConnectedSats.empty()) {
                    continue;
                }
            }

            core::dspa::DijkstraResultEarlyAbort result =
                core::dspa::runDijkstraEarlyAbort(
                    costMatrix,
                    possibleFirstSat,
                    stillConnectedSats
                );

            int distance =
                result.nodes[result.dst].distance;

            if (distance < currentDistance) {
                firstSat =
                    possibleFirstSat;

                lastSat =
                    result.dst;

                currentDistance =
                    distance;
            }
        }

        if (
            firstSat != -1 &&
            lastSat != -1
        ) {
            setRoute(
                dstDev,
                firstSat,
                lastSat,
                false
            );

            setDistance(
                dstDev,
                currentDistance,
                1
            );
        }
    }
}

/*
 * LEGACY FUNCTION
 *
 * DODAGs are no longer built by the terminal.
 *
 * This function remains temporarily because it is still declared
 * in Ter_Net_DODAGRouting.h. It will be removed together with its
 * related attributes after validating the current cleanup.
 */
void Ter_Net_DODAGRouting::buildDodag(
    int rootSat
) {
    EV << "Ter_Net_DODAGRouting::buildDodag() rootSat = "
       << rootSat
       << endl;

    int numSats =
        topologyControl
            ->getNumberOfSatellites();

    dodagParent.assign(
        numSats,
        -1
    );

    dodagRank.assign(
        numSats,
        INT_MAX
    );

    rootSatellite =
        rootSat;

    core::dspa::DijkstraResultFull result =
        core::dspa::runDijkstraFull(
            costMatrix,
            rootSatellite
        );

    for (
        int currentSatId = 0;
        currentSatId < numSats;
        currentSatId++
    ) {
        dodagRank[currentSatId] =
            result.nodes[currentSatId].distance;

        if (
            currentSatId ==
            rootSatellite
        ) {
            dodagParent[currentSatId] =
                -1;

            EV << "[DODAG] sat "
               << currentSatId
               << " is ROOT, rank = 0"
               << endl;

            continue;
        }

        if (
            result.nodes[currentSatId].distance ==
            INT_MAX
        ) {
            dodagParent[currentSatId] =
                -1;

            EV << "[DODAG] sat "
               << currentSatId
               << " unreachable from root"
               << endl;

            continue;
        }

        std::vector<int> path =
            core::dspa::reconstructPath(
                result,
                currentSatId
            );

        if (path.size() >= 2) {
            dodagParent[currentSatId] =
                path[path.size() - 2];

            EV << "[DODAG] sat "
               << currentSatId
               << " parent = "
               << dodagParent[currentSatId]
               << ", rank = "
               << dodagRank[currentSatId]
               << endl;
        }
    }
}

/*
 * LEGACY ACCESSOR
 *
 * The new terminal replication flow does not use this collection.
 * It remains temporarily for header compatibility.
 */
const std::vector<DodagCandidateRoute>&
Ter_Net_DODAGRouting::
getSelectedReplicationRoutes() const {
    return selectedReplicationRoutes;
}

const std::vector<int>&
Ter_Net_DODAGRouting::
getVisibleSatellites() const {
    return visibleSatellites;
}

} // namespace routing

