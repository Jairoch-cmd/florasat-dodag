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
    RoutingBase::initialize(stage);

    if (stage == INITSTAGE_LOCAL) {
        broadcastId = 0;
        queueThreshold = par("queueThreshold");
    }
}

void DDRARouting::handleMessage(cMessage *msg) {
    error("DDRARouting::handleMessage(): Unexpected message.");
}

void DDRARouting::handleTopologyChange(bool topologyChanges) {
    // Enter_Method("handleTopologyChange");
    // reset state
    leftDrops = 0;
    upDrops = 0;
    rightDrops = 0;
    downDrops = 0;

    if (topologyChanges || !failedLinks.empty()) {
        costMatrix = ((topologycontrol::ConstellationTopologyControl *)topologyControl)->getCostMatrix();
        failedLinks.clear();
        knownUnroutableSats.clear();
        clearRoutes();
        applyDynamicRoutes();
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

    int dstSat = header->getDstSat();
    int dstGs = header->getDstGs();
    pkt->insertAtFront(header);

    // check if connected to destination groundstation
    if (getGroundlinkIndex(satId, dstGs) != -1) {
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
        return;
    }

    // check if is non reachable destination
    if (flora::core::utils::set::contains(knownUnroutableSats, dstSat)) {
        sender->dropPacket(pkt, NO_ROUTE_FOUND, false);
        return;
    }

    // get next hop
    try {
        sender->sendMessage(pkt, getNextHop(dstSat), false);
    } catch (const routing::core::NoSuchRouteException &nsre) {
        EV << pkt << " unroutable!" << endl;
        // hop now known
        core::dspa::DijkstraResultEarlyAbort dijkstraRes = core::dspa::runDijkstraEarlyAbort(costMatrix, satId, {dstSat});

        auto path = core::dspa::reconstructPath(dijkstraRes);

        if (path.size() == 0) {
            // no route found
            EV << "Still no route found from " << satId << " to " << dstSat << endl;
            knownUnroutableSats.emplace(dstSat);
            sender->dropPacket(pkt, NO_ROUTE_FOUND, false);
            return;
        };

        int nextSatId = path[1];

        int leftSatId = sat->hasLeftSat() ? sat->getLeftSatId() : -1;
        int upSatId = sat->hasUpSat() ? sat->getUpSatId() : -1;
        int rightSatId = sat->hasRightSat() ? sat->getRightSatId() : -1;
        int downSatId = sat->hasDownSat() ? sat->getDownSatId() : -1;

        if (nextSatId == leftSatId) {
            setRoute(dstSat, ISLDirection::LEFT);
            sender->sendMessage(pkt, ISLDirection::LEFT, false);
        } else if (nextSatId == upSatId) {
            setRoute(dstSat, ISLDirection::UP);
            sender->sendMessage(pkt, ISLDirection::UP, false);
        } else if (nextSatId == rightSatId) {
            setRoute(dstSat, ISLDirection::RIGHT);
            sender->sendMessage(pkt, ISLDirection::RIGHT, false);
        } else if (nextSatId == downSatId) {
            setRoute(dstSat, ISLDirection::DOWN);
            sender->sendMessage(pkt, ISLDirection::DOWN, false);
        } else {
            error("%d is not connected to expected next hop %d", satId, nextSatId);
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
    } else if (header->getType() == PacketType::UNCONGESTED) {
        congestedSats.erase(srcSat);

        // debug logs
#ifndef NDEBUG
        EV_DEBUG << "Satellite " << satId << " received uncongested notification from " << srcSat << endl;
        EV_DEBUG << " -> " << satId << "'s known congested sats: " << flora::core::utils::set::toString(congestedSats.begin(), congestedSats.end()) << endl;
#endif
    } else {
        error("Unexpected type");
    }
    knownUnroutableSats.clear();
    applyDynamicRoutes();
    clearRoutes();
    // recalculateRoutes();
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
    } else if (queueSize == 0 && congestedMsgSent) {
        congestedMsgSent = false;
        createControlPacket(PacketType::UNCONGESTED);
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
    } else if (type == PacketType::UNCONGESTED) {
        name = "DDRA-UNCONGESTED";
    }

    auto header = makeShared<DDRARoutingHeader>();
    header->setSrcSat(satId);
    header->setDstSat(-1);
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

void DDRARouting::applyDynamicRoutes() {
    int numSats = topologyControl->getNumberOfSatellites();
    // apply known link failures
    for (auto it = failedLinks.begin(); it != failedLinks.end(); it++) {
        costMatrix[it->srcSat][it->dstSat] = INT_MAX;
    }

    // apply congested sats
    for (auto it = congestedSats.begin(); it != congestedSats.end(); it++) {
        costMatrix[satId][*it] = INT_MAX;
    }
}

void DDRARouting::recalculateRoutes() {
    clearRoutes();
    int numSats = topologyControl->getNumberOfSatellites();

    int leftSatId = sat->hasLeftSat() ? sat->getLeftSatId() : -1;
    int upSatId = sat->hasUpSat() ? sat->getUpSatId() : -1;
    int rightSatId = sat->hasRightSat() ? sat->getRightSatId() : -1;
    int downSatId = sat->hasDownSat() ? sat->getDownSatId() : -1;

    core::dspa::DijkstraResultFull dijkstraRes = core::dspa::runDijkstraFull(costMatrix, satId);
    for (size_t pSatId = 0; pSatId < numSats; pSatId++) {
        if (pSatId == satId) continue;  // is this sat
        auto path = core::dspa::reconstructPath(dijkstraRes, pSatId);
        if (path.size() == 0) {
            EV_DEBUG << "No route found from " << satId << " to " << pSatId << endl;
            continue;
        };  // no route found
        int nextSatId = path[1];

        if (nextSatId == leftSatId) {
            setRoute(pSatId, ISLDirection::LEFT);
        } else if (nextSatId == upSatId) {
            setRoute(pSatId, ISLDirection::UP);
        } else if (nextSatId == rightSatId) {
            setRoute(pSatId, ISLDirection::RIGHT);
        } else if (nextSatId == downSatId) {
            setRoute(pSatId, ISLDirection::DOWN);
        } else {
            error("%d is not connected to expected next hop %d", satId, nextSatId);
        }
    }

    printForwardingTable();
}

}  // namespace ddra
}  // namespace routing
}  // namespace flora
