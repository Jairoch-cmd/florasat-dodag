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
    EV << "========== [SAT DODAG FORWARD TRACE] ==========" << endl;
    EV << "[SAT DODAG] current satId = " << satId << endl;
    EV << "[SAT DODAG] packet arrived on gate = "
       << pkt->getArrivalGate()->getName() << endl;

    try {
        // Work on a copy only for inspection, so the original packet can still
        // be forwarded by the inherited DDRA packet handler.
        inet::Packet *pktCopy = pkt->dup();

        pktCopy->popAtFront<mac::Base_MacFrame>();
        auto header =
            pktCopy->removeAtFront<routing::ddra::DDRARoutingHeader>();

        auto routingTag = pkt->getTag<routing::CstRoutingTag>();

        int rootSat = header->getDstSat();
        int dstGs = header->getDstGs();

        // Build a local key to detect duplicated copies processed by this
        // satellite. This avoids unnecessary re-forwarding of replicated packets.
        std::string packetKey =
            std::to_string(routingTag->getSrcId()) + "_" +
            std::to_string(header->getSrcGs()) + "_" +
            std::to_string(rootSat) + "_" +
            std::to_string(dstGs);

        if (seenPackets.count(packetKey)) {
            EV << "[DODAG DUPLICATE] Packet already processed in sat "
               << satId << ", dropping duplicate. key = "
               << packetKey << endl;

            delete pktCopy;
            delete pkt;
            return;
        }

        seenPackets.insert(packetKey);

        EV << "[SAT DODAG] packet root/dstSat = "
           << rootSat << endl;
        EV << "[SAT DODAG] packet dstGs = "
           << dstGs << endl;

        EV << "-----------------------------------" << endl;
        EV << "[DODAG CHECK]" << endl;
        EV << "[DODAG CHECK] currentSat = "
           << satId << endl;
        EV << "[DODAG CHECK] packetRoot = "
           << rootSat << endl;

        // Check the DODAG information associated with the packet root.
        if (rootSat >= 0 && rootSat < (int)dodagParent.size()) {

            EV << "[DODAG CHECK] parent toward root = "
               << dodagParent[rootSat] << endl;

            EV << "[DODAG CHECK] rank toward root = "
               << dodagRank[rootSat] << endl;

            if (rootSat != satId) {
                EV << "[DODAG CHECK] next hop according to DODAG table = "
                   << getNextHop(rootSat) << endl;
            } else {
                EV << "[DODAG CHECK] already at DODAG root" << endl;
            }

        } else {
            EV << "[DODAG CHECK] root/dstSat not assigned yet" << endl;
        }

        EV << "-----------------------------------" << endl;

        delete pktCopy;

    } catch (...) {
        EV << "[SAT DODAG] could not inspect packet header safely" << endl;
    }

    EV << "[SAT DODAG] packet before inherited DDRA handling" << endl;
    EV << "===============================================" << endl;

    // Actual forwarding is still performed by the DDRA packet handling
    // mechanism, using the forwarding table built by this module.
    Sat_Net_DDRARouting::handlePacket(pkt);
}

void Sat_Net_DODAGRouting::recalculateRoutes() {
    EV << "Sat_Net_DODAGRouting::recalculateRoutes()" << endl;
    EV << "[SAT DODAG] satId: " << satId << endl;

    clearRoutes();

    int numSats = topologyControl->getNumberOfSatellites();

    // One parent and one rank are stored for each possible DODAG root.
    dodagParent.assign(numSats, -1);
    dodagRank.assign(numSats, INT_MAX);

    int leftSatId  = sat->hasLeftSat()  ? sat->getLeftSatId()  : -1;
    int upSatId    = sat->hasUpSat()    ? sat->getUpSatId()    : -1;
    int rightSatId = sat->hasRightSat() ? sat->getRightSatId() : -1;
    int downSatId  = sat->hasDownSat()  ? sat->getDownSatId()  : -1;

    // Build local forwarding information for every possible DODAG root.
    for (int rootSat = 0; rootSat < numSats; rootSat++) {

        if (rootSat == satId) {
            dodagParent[rootSat] = -1;
            dodagRank[rootSat] = 0;
            continue;
        }

        // Compute shortest paths from the root satellite to the constellation.
        core::dspa::DijkstraResultFull result =
            core::dspa::runDijkstraFull(costMatrix, rootSat);

        if (result.nodes[satId].distance == INT_MAX) {
            EV << "[SAT DODAG] sat " << satId
               << " cannot reach root " << rootSat << endl;
            continue;
        }

        // Reconstruct the path and select the previous node as parent.
        std::vector<int> path =
            core::dspa::reconstructPath(result, satId);

        if (path.size() < 2) {
            EV << "[SAT DODAG] invalid path from root "
               << rootSat << " to sat " << satId << endl;
            continue;
        }

        int parentSat = path[path.size() - 2];

        dodagParent[rootSat] = parentSat;
        dodagRank[rootSat] = result.nodes[satId].distance;

        EV << "[SAT DODAG] root = " << rootSat
           << ", sat = " << satId
           << ", parent = " << parentSat
           << ", rank = " << result.nodes[satId].distance
           << endl;

        // Translate the selected parent into the corresponding ISL direction.
        if (parentSat == leftSatId) {
            setRoute(rootSat, ISLDirection::LEFT);

        } else if (parentSat == upSatId) {
            setRoute(rootSat, ISLDirection::UP);

        } else if (parentSat == rightSatId) {
            setRoute(rootSat, ISLDirection::RIGHT);

        } else if (parentSat == downSatId) {
            setRoute(rootSat, ISLDirection::DOWN);

        } else {
            EV << "[SAT DODAG] parent " << parentSat
               << " is not a direct neighbor of sat " << satId << endl;
        }
    }

    printForwardingTable();
}

} // namespace routing
}
