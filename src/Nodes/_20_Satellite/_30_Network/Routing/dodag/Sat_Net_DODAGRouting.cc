/*
 * Sat_Net_DODAGRouting.cc
 *
 *  Created on: Jun 26, 2026
 *      Author: Jairo Chacana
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

    leftDrops = 0;
    upDrops = 0;
    rightDrops = 0;
    downDrops = 0;

    if (topologyChanges || !failedLinks.empty()) {
        EV << "[SAT DODAG] inside topologyChanges" << endl;

        costMatrix =
            ((topologycontrol::ConstellationTopologyControl*) topologyControl)->getCostMatrix();

        failedLinks.clear();
        knownUnroutableSats.clear();
        clearRoutes();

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
        inet::Packet *pktCopy = pkt->dup();

        pktCopy->popAtFront<mac::Base_MacFrame>();
        auto header = pktCopy->removeAtFront<routing::ddra::DDRARoutingHeader>();

        int rootSat = header->getDstSat();
        int dstGs = header->getDstGs();

        EV << "[SAT DODAG] packet root/dstSat = " << rootSat << endl;
        EV << "[SAT DODAG] packet dstGs = " << dstGs << endl;

        if (rootSat >= 0 && rootSat < (int)dodagParent.size()) {
            EV << "[SAT DODAG] parent toward root = "
               << dodagParent[rootSat] << endl;

            EV << "[SAT DODAG] rank toward root = "
               << dodagRank[rootSat] << endl;

            if (rootSat != satId) {
                EV << "[SAT DODAG] nextHop direction = "
                   << getNextHop(rootSat) << endl;
            } else {
                EV << "[SAT DODAG] current satellite is root" << endl;
            }
        } else {
            EV << "[SAT DODAG] root/dstSat not assigned yet" << endl;
        }

        delete pktCopy;

    } catch (...) {
        EV << "[SAT DODAG] could not inspect packet header safely" << endl;
    }

    EV << "[SAT DODAG] packet before inherited DDRA handling" << endl;
    EV << "===============================================" << endl;

    Sat_Net_DDRARouting::handlePacket(pkt);
}


void Sat_Net_DODAGRouting::recalculateRoutes() {
    EV << "Sat_Net_DODAGRouting::recalculateRoutes()" << endl;
    EV << "[SAT DODAG] satId: " << satId << endl;

    clearRoutes();

    int numSats = topologyControl->getNumberOfSatellites();

    dodagParent.assign(numSats, -1);
    dodagRank.assign(numSats, INT_MAX);

    int leftSatId  = sat->hasLeftSat()  ? sat->getLeftSatId()  : -1;
    int upSatId    = sat->hasUpSat()    ? sat->getUpSatId()    : -1;
    int rightSatId = sat->hasRightSat() ? sat->getRightSatId() : -1;
    int downSatId  = sat->hasDownSat()  ? sat->getDownSatId()  : -1;

    for (int rootSat = 0; rootSat < numSats; rootSat++) {

        if (rootSat == satId) {
            dodagParent[rootSat] = -1;
            dodagRank[rootSat] = 0;
            continue;
        }

        core::dspa::DijkstraResultFull result =
            core::dspa::runDijkstraFull(costMatrix, rootSat);

        if (result.nodes[satId].distance == INT_MAX) {
            EV << "[SAT DODAG] sat " << satId
               << " cannot reach root " << rootSat << endl;
            continue;
        }

        std::vector<int> path = core::dspa::reconstructPath(result, satId);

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

}
