/*
 * DDRARouting.cc
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#include "DDRARouting.h"

namespace flora {
namespace routing {
namespace ddra {

Define_Module(DDRARouting);

void DDRARouting::initialize(int stage) {
    ClockUserModuleMixin::initialize(stage);

    if (stage == INITSTAGE_LOCAL) {
        broadcastId = 0;
        queueThreshold = par("queueThreshold");
        timeSliceInterval = par("timeSliceLength").doubleValue();
        timeSliceTimer = new ClockEvent("TimeSliceTimer");
        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    }
}

void DDRARouting::handleMessage(cMessage *msg) {
    if (msg == timeSliceTimer) {
        // reset state
        leftDrops = 0;
        upDrops = 0;
        rightDrops = 0;
        downDrops = 0;

        // clear dynamic state
        congestedMsgSent = false;
        congestedSats.clear();
        failedLinks.clear();
        costMatrix.clear();

        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    } else {
        error("DDRARouting::handleMessage(): Unexpected events.");
    }
}

void DDRARouting::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    costMatrix.clear();
}

void DDRARouting::preparePacket(inet::Packet *pkt) {
    Enter_Method("preparePacket");
    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();
    int lastSat = cstHeader->getDstSat();
    if (!assignRoute(pkt, std::set<int>{lastSat})) {
        // if no route was found
        throw routing::core::NoSuchRouteException(cstHeader->getDstGs());
    }
}

void DDRARouting::wrapUpPacket(inet::Packet *pkt) {
    Enter_Method("wrapUpPacket");

    if (pkt->getTag<routing::CstRoutingTag>()->getType() == routing::CstPacketType::NORMAL) {
        auto header = pkt->removeAtFront<DDRARoutingHeader>();
    }
}

void DDRARouting::handlePacket(inet::Packet *pkt) {
    Enter_Method("handlePacket");

    auto header = pkt->removeAtFront<DDRARoutingHeader>();

    if (header->getType() != PacketType::NORMAL) {
        handleControlPacket(header);
        delete pkt;
        return;
    }

    int hop = header->getHop();
    int dstGs = header->getDstGs();
    int routeLength = header->getRouteArraySize();
    header->setHop(hop + 1);
    pkt->insertAtFront(header);

    EV << "We are at hop " << hop << " the route is " << routeLength << " long" << endl;
    EV << "Next hops: ";
    for (size_t i = 0; i < routeLength; i++) {
        EV << header->getRoute(i) << ",";
    }
    EV << endl;

    if (hop >= routeLength) {
        if (getGroundlinkIndex(satId, dstGs) != -1) {
            sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
        } else {
            EV << "Route expired. Reroute..." << endl;
            std::set<int> sats = topologyControl->getGroundstationInfo(dstGs)->getSatellites();
            pkt->removeAtFront<DDRARoutingHeader>();
            // try to find new route
            if (assignRoute(pkt, sats)) {
                // if new route was found
                handlePacket(pkt);
            } else {
                // if no new route exists
                sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
            }
        }
    } else {
        int nextSatId = header->getRoute(hop);
        // forward packet
        if (sat->hasLeftSat() && sat->getLeftSatId() == nextSatId && leftDrops < 3) {
            sender->sendMessage(pkt, ISLDirection::LEFT, false, -1);
        } else if (sat->hasUpSat() && sat->getUpSatId() == nextSatId && upDrops < 3) {
            sender->sendMessage(pkt, ISLDirection::UP, false, -1 && rightDrops < 3);
        } else if (sat->hasRightSat() && sat->getRightSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::RIGHT, false, -1);
        } else if (sat->hasDownSat() && sat->getDownSatId() == nextSatId && downDrops < 3) {
            sender->sendMessage(pkt, ISLDirection::DOWN, false, -1);
        } else {
            EV << "Route expired, congested or failed. Reroute..." << endl;
            std::set<int> sats = topologyControl->getGroundstationInfo(dstGs)->getSatellites();
            pkt->removeAtFront<DDRARoutingHeader>();
            // try to find new route
            if (assignRoute(pkt, sats)) {
                // if new route was found
                handlePacket(pkt);
            } else {
                // if no new route exists
                sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
            }
        }
    }
}

void DDRARouting::handleMaxHopsReached(Packet *pkt) {
    auto header = pkt->peekAtFront<DDRARoutingHeader>();
    if (header->getType() == PacketType::NORMAL) {
        sender->dropPacket(pkt, PacketDropReason::HOP_LIMIT_REACHED, false);
    } else {
        handleControlPacket(header);
        delete pkt;
    }
}

void DDRARouting::handleControlPacket(inet::Ptr<const flora::routing::ddra::DDRARoutingHeader> header) {
    int srcSat = header->getSrcSat();

    if (header->getType() == PacketType::CONGESTED) {
        // update state of satellite
        congestedSats.emplace(srcSat);

        // debug logs
#ifndef NDEBUG
        EV_DEBUG << "Satellite " << satId << " received congested notification from " << srcSat << endl;
        EV_DEBUG << " -> " << satId << "'s known congested sats: " << flora::core::utils::set::toString(congestedSats.begin(), congestedSats.end()) << endl;
#endif
    } else if (header->getType() == PacketType::FAILURE) {
        int targetSat = header->getFailureTarget();
        ASSERT(targetSat != -1);

#ifndef NDEBUG
        EV_DEBUG << satId << " received that " << srcSat << " has no longer a connection to " << targetSat << endl;
#endif

        FailedLink fLink = createFailedLink(satId, targetSat);
        failedLinks.emplace_back(fLink);
    } else {
        error("Unexpected type");
    }
}

void DDRARouting::handlePacketDrop(Packet *pkt, PacketDropReason reason) {
    Enter_Method("handlePacketDrop");
    if (reason != PacketDropReason::INTERFACE_DOWN) {
        return;
    }

    ISLDirection direction = pkt->getTag<SendOnTag>()->getDir();

    int dropId = -1;
    switch (direction) {
        case ISLDirection::LEFT: {
            leftDrops += 1;
            if (leftDrops == 3 && sat->hasLeftSat()) {
                dropId = sat->getLeftSatId();
            }
        } break;
        case ISLDirection::UP: {
            upDrops += 1;
            if (upDrops == 3 && sat->hasUpSat()) {
                dropId = sat->getUpSatId();
            }
        } break;
        case ISLDirection::RIGHT: {
            rightDrops += 1;
            if (rightDrops == 3 && sat->hasRightSat()) {
                dropId = sat->getRightSatId();
            }
        } break;
        case ISLDirection::DOWN: {
            downDrops += 1;
            if (downDrops == 3 && sat->hasDownSat()) {
                dropId = sat->getDownSatId();
            }
        } break;
        case ISLDirection::GROUNDLINK: {
            return;
        } break;
        default:
            break;
    }

    if (dropId != -1) {
        FailedLink fLink = createFailedLink(satId, dropId);
        failedLinks.emplace_back(fLink);

        // broadcast to neighbor satellites
        createControlPacket(PacketType::FAILURE, dropId);
    }
}

void DDRARouting::handleQueueSize(int queueSize, int maxQueueSize) {
    Enter_Method("handleQueueSize");

    if (queueSize > queueThreshold && !congestedMsgSent) {
        congestedMsgSent = true;
        createControlPacket(PacketType::CONGESTED);
        // inet::Packet *controlPacket = createControlPacket(PacketType::CONGESTED);
        // broadcastPacket(controlPacket);
    } else if (queueSize < queueThreshold && congestedMsgSent) {
        congestedMsgSent = false;
    }
}

void DDRARouting::createControlPacket(PacketType type, int failureTargetSat) {
    if (type == PacketType::NORMAL)
        error("DDRARouting::createControlPacket: PacketType::NORMAL not allowed!");

    const char *name = nullptr;
    if (type == PacketType::CONGESTED) {
        name = "DDRA-CONGESTED";
    } else if (type == PacketType::FAILURE) {
        name = "DDRA-FAILURE";
    }

    auto header = makeShared<DDRARoutingHeader>();
    header->setSrcSat(satId);
    header->setDstGs(-1);
    header->setType(type);
    header->setFailureTarget(failureTargetSat);
    header->setChunkLength(B(20));

    // satellites
    if (sat->hasLeftSat() && leftDrops < 3) {
        inet::Packet *pkt = createControlPacketBase(name, sat->getLeftSatId(), -1, 1);
        pkt->insertAtFront(header->dupShared());
        sender->sendMessage(pkt, ISLDirection::LEFT, true);
    }
    if (sat->hasUpSat() && upDrops < 3) {
        inet::Packet *pkt = createControlPacketBase(name, sat->getUpSatId(), -1, 1);
        pkt->insertAtFront(header->dupShared());
        sender->sendMessage(pkt, ISLDirection::UP, true);
    }
    if (sat->hasRightSat() && rightDrops < 3) {
        inet::Packet *pkt = createControlPacketBase(name, sat->getRightSatId(), -1, 1);
        pkt->insertAtFront(header->dupShared());
        sender->sendMessage(pkt, ISLDirection::RIGHT, true);
    }
    if (sat->hasDownSat() && downDrops < 3) {
        inet::Packet *pkt = createControlPacketBase(name, sat->getDownSatId(), -1, 1);
        pkt->insertAtFront(header->dupShared());
        sender->sendMessage(pkt, ISLDirection::DOWN, true);
    }

    // groundstations
    int numGs = topologyControl->getNumberOfGroundstations();
    for (size_t gsId = 0; gsId < numGs; gsId++) {
        if (getGroundlinkIndex(satId, gsId) != -1) {
            inet::Packet *pkt = createControlPacketBase(name, -1, gsId, 1);
            header->setDstGs(gsId);
            pkt->insertAtFront(header->dupShared());
            sender->sendMessage(pkt, ISLDirection::GROUNDLINK, true, gsId);
        }
    }
}

bool DDRARouting::assignRoute(inet::Packet *pkt, const std::set<int> &pSats) {
    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();

    if (pSats.empty()) {
        return false;
    }

    applyDynamicRoutes();

    // run dijkstra to get shortest path to all satellites
    core::dspa::DijkstraResultEarlyAbort dijkstraEarlyAbort = core::dspa::runDijkstraEarlyAbort(costMatrix, satId, pSats);
    std::vector<int> path = core::dspa::reconstructPath(dijkstraEarlyAbort);

    if (path.empty()) {
        return false;
    }

    // get header
    auto ddraHeader = makeShared<DDRARoutingHeader>();

    // set header fields
    ddraHeader->setType(PacketType::NORMAL);
    ddraHeader->setSrcSat(sat->getId());
    ddraHeader->setDstGs(cstHeader->getDstGs());
    ddraHeader->setChunkLength(B(45));
    int pathLength = std::max(path.size() - 1, (size_t)0);
    EV << "Calculated route:" << endl;
    ddraHeader->setRouteArraySize(pathLength);
    for (size_t i = 0; i < pathLength; i++) {
        ddraHeader->setRoute(i, path[i + 1]);
        EV << path[i + 1] << ",";
    }
    EV << endl;

    pkt->insertAtFront(ddraHeader);

    return true;
}

void DDRARouting::applyDynamicRoutes() {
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
