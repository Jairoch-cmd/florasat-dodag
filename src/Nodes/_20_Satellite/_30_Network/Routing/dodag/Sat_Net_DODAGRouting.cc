/*
 * Sat_Net_DODAGRouting.cc
 *
 *  Created on: Jun 26, 2026
 *      Author: Jairo Chacana
 *
 *  Satellite-side routing module for the DODAG-based routing prototype.
 *  This module extends the original DDRA satellite routing behavior by
 *  building DODAG forwarding tables and tracing packet forwarding decisions.
 */

#include "Sat_Net_DODAGRouting.h"

#include <cmath>

#include "Global/Messages/_20_Data_Link/KiWanMacFrame_m.h"

namespace routing {

Define_Module(Sat_Net_DODAGRouting);

void Sat_Net_DODAGRouting::initialize(int stage) {
    Sat_Net_DDRARouting::initialize(stage);

    EV << "******** SAT DODAG initialize stage = "
       << stage
       << " satId = "
       << satId
       << endl;
}

void Sat_Net_DODAGRouting::handleTopologyChange(bool topologyChanges) {
    EV << "Sat_Net_DODAGRouting::handleTopologyChange" << endl;

    // Reset drop counters inherited from DDRA.
    leftDrops = 0;
    upDrops = 0;
    rightDrops = 0;
    downDrops = 0;

    // Recalculate DODAG-based forwarding tables whenever the topology changes
    // or when failed links have been reported.
    if (topologyChanges || !failedLinks.empty()) {
        EV << "[SAT DODAG] inside topologyChanges" << endl;

        costMatrix =
            ((topologycontrol::ConstellationTopologyControl*) topologyControl)->getCostMatrix();

        failedLinks.clear();
        knownUnroutableSats.clear();
        clearRoutes();

        // Keep DDRA dynamic route handling and then rebuild the DODAG tables.
        applyDynamicRoutes();
        recalculateRoutes();
    }
}



void Sat_Net_DODAGRouting::handlePacket(inet::Packet *pkt) {
    Enter_Method("handlePacket");

    EV << "========== [SAT DODAG-GS FORWARDING] =========="
       << endl;

    EV << "[SAT DODAG-GS] current satId = "
       << satId
       << endl;

    EV << "[SAT DODAG-GS] arrival gate = "
       << pkt->getArrivalGate()->getName()
       << endl;

    auto routingTag =
        pkt->getTagForUpdate<routing::CstRoutingTag>();

    /*
     * Remove the lower-layer MAC frame and routing header so that
     * the routing information can be inspected and updated.
     */
    auto macFrame =
        pkt->popAtFront<mac::Base_MacFrame>();

    auto header =
        pkt->removeAtFront<
            routing::ddra::DDRARoutingHeader
        >();

    /*
     * Control packets continue using the original DDRA mechanism.
     * Reinsert the headers before delegating their processing.
     */
    if (
        header->getType() !=
        routing::ddra::PacketType::NORMAL
    ) {
        pkt->insertAtFront(header);
        pkt->insertAtFront(macFrame);

        Sat_Net_DDRARouting::handlePacket(pkt);
        return;
    }

    int dstGs =
        header->getDstGs();

    /*
     * The terminal sends the packet without selecting a Ground Station.
     *
     * A GS is selected when the packet enters the constellation for
     * the first time or when the previously selected GS is no longer
     * reachable from the current satellite.
     */
    bool mustSelectGroundStation =
        dstGs < 0 ||
        dstGs >=
            static_cast<int>(
                dodagRankByGs.size()
            ) ||
        satId >=
            static_cast<int>(
                dodagRankByGs[dstGs].size()
            ) ||
        dodagRankByGs[dstGs][satId] ==
            INT_MAX;

    if (mustSelectGroundStation) {
        int previousGs =
            dstGs;

        dstGs =
            getBestGroundStationForCurrentSat();

        if (dstGs == -1) {
            EV << "[SAT DODAG-GS] No reachable Ground Station "
               << "from sat "
               << satId
               << ". Dropping packet."
               << endl;

            pkt->insertAtFront(header);
            pkt->insertAtFront(macFrame);

            sender->dropPacket(
                pkt,
                NO_ROUTE_FOUND,
                false
            );

            return;
        }

        /*
         * Store the selected Ground Station in the packet header.
         */
        header->setDstGs(
            dstGs
        );

        if (previousGs < 0) {
            EV << "[SAT DODAG-GS] First satellite selected GS "
               << dstGs
               << " with rank "
               << dodagRankByGs[dstGs][satId]
               << endl;

        } else {
            EV << "[SAT DODAG-GS] Previous GS "
               << previousGs
               << " is no longer reachable. Switching to GS "
               << dstGs
               << " with rank "
               << dodagRankByGs[dstGs][satId]
               << endl;
        }
    }

    /*
     * Keep the routing tag consistent on every satellite.
     *
     * Base_Routing convention:
     *   dstGsOrDev == 0 -> Ground Station
     *   dstGsOrDev == 1 -> terminal/device
     */
    routingTag->setDstId(
        dstGs
    );

    routingTag->setDstGsOrDev(
        0
    );




    /*
     * Build a local identifier from the original KiWan frame.
     *
     * Replicated copies of the same LoRa transmission preserve:
     *   - source node ID;
     *   - frame ID;
     *   - repetition number.
     *
     * This allows the satellite to discard converging copies of the
     * same transmission without incorrectly discarding later packets
     * generated by the same terminal.
     */
    auto kiWanFrame =
        inet::dynamicPtrCast<const mac::KiWanFrame>(
            macFrame
        );

    if (kiWanFrame == nullptr) {
        EV << "[DODAG DUPLICATE] Could not obtain KiWanFrame at sat "
           << satId
           << ". Dropping packet."
           << endl;

        pkt->insertAtFront(header);
        pkt->insertAtFront(macFrame);

        sender->dropPacket(
            pkt,
            NO_ROUTE_FOUND,
            false
        );

        return;
    }

    std::string packetKey =
        std::to_string(
            kiWanFrame->getSrcId()
        ) +
        "_" +
        std::to_string(
            kiWanFrame->getId()
        ) +
        "_" +
        std::to_string(
            kiWanFrame->getRepetition()
        );

    EV << "[DODAG DUPLICATE] Packet key = "
       << packetKey
       << ", satId = "
       << satId
       << endl;

    if (
        seenPackets.count(packetKey)
    ) {
        EV << "[DODAG DUPLICATE] Packet already processed by sat "
           << satId
           << ", dropping duplicate. key = "
           << packetKey
           << endl;

        take(pkt);
        delete pkt;

        return;
    }

    seenPackets.insert(
        packetKey
    );

    EV << "[SAT DODAG-GS] selected GS = "
       << dstGs
       << endl;

    EV << "[SAT DODAG-GS] current rank = "
       << dodagRankByGs[dstGs][satId]
       << endl;

    EV << "[DODAG METRICS] Current ISL hop count = "
       << header->getIslHopCount()
       << endl;

    /*
     * Check whether this satellite has a direct ground link to the
     * selected Ground Station.
     */
    int groundLinkIndex =
        getGroundlinkIndex(
            satId,
            dstGs,
            routingTag->getDstGsOrDev()
        );

    Sta *selectedGsInfo =
        topologyControl
            ->getGroundstationInfo(
                dstGs
            );

    bool gsReportsCurrentSatVisible =
        false;

    if (selectedGsInfo != nullptr) {
        const std::set<int>& visibleSats =
            selectedGsInfo
                ->getSatellites();

        gsReportsCurrentSatVisible =
            visibleSats.find(satId) !=
            visibleSats.end();
    }

    EV << "[SAT DODAG-GS DEBUG] satId = "
       << satId
       << ", dstGs = "
       << dstGs
       << ", dstGsOrDev = "
       << routingTag->getDstGsOrDev()
       << ", groundLinkIndex = "
       << groundLinkIndex
       << ", GS reports sat visible = "
       << gsReportsCurrentSatVisible
       << endl;

    /*
     * If the current satellite has a direct ground link to the selected
     * Ground Station, the packet has reached the final satellite of the
     * DODAG.
     *
     * This transmission does not increase islHopCount because it is a
     * satellite-to-GS link, not an inter-satellite link.
     */
    if (groundLinkIndex != -1) {
        EV << "[SAT DODAG-GS] sat "
           << satId
           << " is directly connected to GS "
           << dstGs
           << ". Sending through GROUNDLINK."
           << endl;

        EV << "[DODAG METRICS] Copy reached final satellite with "
           << header->getIslHopCount()
           << " ISL hop(s)"
           << endl;

        pkt->insertAtFront(header);
        pkt->insertAtFront(macFrame);

        sender->sendMessage(
            pkt,
            ISLDirection::GROUNDLINK,
            false,
            dstGs
        );

        return;
    }

    /*
     * The satellite is not directly connected to the GS, so it must
     * forward the packet to its parent in the selected DODAG.
     */
    int parentSat =
        getParentTowardGroundStation(
            dstGs
        );

    if (parentSat < 0) {
        EV << "[SAT DODAG-GS] No valid parent from sat "
           << satId
           << " toward GS "
           << dstGs
           << ". Dropping packet."
           << endl;

        pkt->insertAtFront(header);
        pkt->insertAtFront(macFrame);

        sender->dropPacket(
            pkt,
            NO_ROUTE_FOUND,
            false
        );

        return;
    }

    EV << "[SAT DODAG-GS] parent toward GS "
       << dstGs
       << " = "
       << parentSat
       << endl;

    int leftSatId =
        sat->hasLeftSat()
            ? sat->getLeftSatId()
            : -1;

    int upSatId =
        sat->hasUpSat()
            ? sat->getUpSatId()
            : -1;

    int rightSatId =
        sat->hasRightSat()
            ? sat->getRightSatId()
            : -1;

    int downSatId =
        sat->hasDownSat()
            ? sat->getDownSatId()
            : -1;

    /*
     * Determine the physical ISL direction corresponding to the
     * DODAG parent.
     */
    ISLDirection forwardingDirection;

    const char *forwardingDirectionName =
        nullptr;

    bool validDirection =
        true;

    if (parentSat == leftSatId) {
        forwardingDirection =
            ISLDirection::LEFT;

        forwardingDirectionName =
            "LEFT";

    } else if (parentSat == upSatId) {
        forwardingDirection =
            ISLDirection::UP;

        forwardingDirectionName =
            "UP";

    } else if (parentSat == rightSatId) {
        forwardingDirection =
            ISLDirection::RIGHT;

        forwardingDirectionName =
            "RIGHT";

    } else if (parentSat == downSatId) {
        forwardingDirection =
            ISLDirection::DOWN;

        forwardingDirectionName =
            "DOWN";

    } else {
        validDirection =
            false;
    }

    /*
     * Do not increase the hop counter if the parent is not a valid
     * neighboring satellite and no ISL transmission will occur.
     */
    if (!validDirection) {
        EV << "[SAT DODAG-GS] parent "
           << parentSat
           << " is not a direct neighbor of sat "
           << satId
           << ". Dropping packet."
           << endl;

        pkt->insertAtFront(header);
        pkt->insertAtFront(macFrame);

        sender->dropPacket(
            pkt,
            NO_ROUTE_FOUND,
            false
        );

        return;
    }

    /*
     * The copy is about to cross one valid inter-satellite link.
     */
    header->setIslHopCount(
        header->getIslHopCount() + 1
    );

    EV << "[DODAG METRICS] ISL hop "
       << header->getIslHopCount()
       << ": sat "
       << satId
       << " -> sat "
       << parentSat
       << ", direction = "
       << forwardingDirectionName
       << ", dstGs = "
       << dstGs
       << endl;

    EV << "[SAT DODAG-GS] forwarding "
       << forwardingDirectionName
       << endl;

    /*
     * Reinsert the headers before sending the packet to the next
     * satellite.
     */
    pkt->insertAtFront(header);
    pkt->insertAtFront(macFrame);

    sender->sendMessage(
        pkt,
        forwardingDirection,
        false
    );

    EV << "================================================"
       << endl;
}





void Sat_Net_DODAGRouting::recalculateRoutes() {
    EV << "Sat_Net_DODAGRouting::recalculateRoutes()" << endl;
    EV << "[SAT DODAG-GS] loading global DODAG tables for satId = "
       << satId
       << endl;

    /*
     * The inherited DDRA forwarding table is not used as the main
     * DODAG table, but it is cleared to avoid keeping obsolete routes.
     */
    clearRoutes();

    /*
     * The global DODAGs are built centrally by
     * ConstellationTopologyControl after every topology change.
     *
     * The satellite does not execute Dijkstra anymore. It only reads
     * the parent/rank tables generated for every Ground Station.
     */
    auto constellationTopologyControl =
        check_and_cast<
            topologycontrol::ConstellationTopologyControl *
        >(topologyControl);

    dodagParentByGs =
        constellationTopologyControl->getDodagParentByGs();

    dodagRankByGs =
        constellationTopologyControl->getDodagRankByGs();

    /*
     * Basic validation to ensure that the global tables are available
     * and have the expected dimensions.
     */
    const int numGs =
        topologyControl->getNumberOfGroundstations();

    const int numSats =
        topologyControl->getNumberOfSatellites();

    if (static_cast<int>(dodagParentByGs.size()) != numGs ||
        static_cast<int>(dodagRankByGs.size()) != numGs) {

        EV_WARN << "[SAT DODAG-GS] Global DODAG tables are not ready. "
                << "Expected "
                << numGs
                << " GS rows, but received parent rows = "
                << dodagParentByGs.size()
                << " and rank rows = "
                << dodagRankByGs.size()
                << endl;

        dodagParentByGs.assign(
            numGs,
            std::vector<int>(numSats, -1)
        );

        dodagRankByGs.assign(
            numGs,
            std::vector<int>(numSats, INT_MAX)
        );

        return;
    }

    for (int gsId = 0; gsId < numGs; gsId++) {
        if (static_cast<int>(dodagParentByGs[gsId].size()) != numSats ||
            static_cast<int>(dodagRankByGs[gsId].size()) != numSats) {

            EV_WARN << "[SAT DODAG-GS] Invalid global DODAG row for GS "
                    << gsId
                    << ". Expected "
                    << numSats
                    << " satellite entries."
                    << endl;

            dodagParentByGs[gsId].assign(
                numSats,
                -1
            );

            dodagRankByGs[gsId].assign(
                numSats,
                INT_MAX
            );
        }
    }

    /*
     * Print only the information relevant to the current satellite.
     * This confirms that the satellite is reading the global tables
     * instead of calculating its own DODAG.
     */
    for (int gsId = 0; gsId < numGs; gsId++) {
        int parent =
            dodagParentByGs[gsId][satId];

        int rank =
            dodagRankByGs[gsId][satId];

        if (rank == INT_MAX) {
            EV << "[SAT DODAG-GS] GS = "
               << gsId
               << ", sat = "
               << satId
               << ", unreachable in global DODAG"
               << endl;
        } else {
            EV << "[SAT DODAG-GS] GS = "
               << gsId
               << ", sat = "
               << satId
               << ", global parent = "
               << parent
               << ", global rank = "
               << rank
               << endl;
        }
    }

    EV << "[SAT DODAG-GS] Global DODAG information loaded for sat "
       << satId
       << " at simulation time "
       << simTime()
       << endl;
}



int Sat_Net_DODAGRouting::getBestGroundStationForCurrentSat() const {
    int bestGs = -1;
    int bestRank = INT_MAX;

    for (int gsId = 0; gsId < (int)dodagRankByGs.size(); gsId++) {
        if (satId >= (int)dodagRankByGs[gsId].size()) continue;

        int rank = dodagRankByGs[gsId][satId];

        if (rank < bestRank) {
            bestRank = rank;
            bestGs = gsId;
        }
    }

    return bestGs;
}

int Sat_Net_DODAGRouting::getParentTowardGroundStation(int dstGs) const {
    if (dstGs < 0 || dstGs >= (int)dodagParentByGs.size()) return -1;
    if (satId < 0 || satId >= (int)dodagParentByGs[dstGs].size()) return -1;

    return dodagParentByGs[dstGs][satId];
}

} // namespace routing

