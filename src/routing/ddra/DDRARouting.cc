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
        for (auto it = failedLinks.begin(); it != failedLinks.end(); it++) {
            it->second.clear();
        }

        // only recalculate if there were dynamic changes
        if (dynamicRoutesCreated == true) {
            calculateRoutingTable();
            dynamicRoutesCreated = false;
        }

        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    } else {
        error("DDRARouting::handleMessage(): Unexpected events.");
    }
}

void DDRARouting::handleTopologyChange() {
    Enter_Method("handleTopologyChange");
    calculateRoutingTable();
}

void DDRARouting::calculateRoutingTable() {
    auto costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

    // remove links to congestedSats
    for (int id : congestedSats) {
        costMatrix[satId][id] = INT_MAX;
    }

    // remove links to failed sats
    for (auto it = failedLinks.begin(); it != failedLinks.end(); it++) {
        int from = it->first;
        for (auto dest = it->second.begin(); dest != it->second.end(); dest++) {
            costMatrix[from][*dest] = INT_MAX;
        }
    }

    auto forwardingTable = static_cast<ForwardingTable *>(sat->getSubmodule("forwardingTable"));
    forwardingTable->clearRoutes();

    if (core::dspa::isSatelliteConnected(costMatrix, satId)) {
        // run dijkstra to get shortest path to all satellites
        core::dspa::DijkstraResultFull dijkstraResultFull = core::dspa::runDijkstraFull(costMatrix, satId);
        for (size_t gsId = 0; gsId < topologyControl->getNumberOfGroundstations(); gsId++) {
            auto gs = topologyControl->getGroundstationInfo(gsId);

            // get lastSatellite with shortest distance
            int nearestSat = core::dspa::getNearestId(dijkstraResultFull, gs->getSatellites());

            // update forwarding table accordingly
            if (nearestSat == satId) {
                forwardingTable->setRoute(gsId, isldirection::GROUNDLINK);
            } else {
                int nextSatId = core::dspa::reconstructPath(dijkstraResultFull, nearestSat)[1];
                if (sat->hasLeftSat() && sat->getLeftSatId() == nextSatId) {
                    forwardingTable->setRoute(gsId, isldirection::LEFT);
                } else if (sat->hasUpSat() && sat->getUpSatId() == nextSatId) {
                    forwardingTable->setRoute(gsId, isldirection::UP);
                } else if (sat->hasRightSat() && sat->getRightSatId() == nextSatId) {
                    forwardingTable->setRoute(gsId, isldirection::RIGHT);
                } else if (sat->hasDownSat() && sat->getDownSatId() == nextSatId) {
                    forwardingTable->setRoute(gsId, isldirection::DOWN);
                } else {
                    error("Path not found.");
                }
            }
        }
    }
#ifndef NDEBUG
    forwardingTable->printForwardingTable();
#endif
}

void DDRARouting::preparePacket(inet::Packet *pkt) {
    Enter_Method("preparePacket");

    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();
    auto ddraHeader = makeShared<DDRARoutingHeader>();
    ddraHeader->setSrcSat(sat->getId());
    ddraHeader->setDstGs(cstHeader->getDstGs());
    ddraHeader->setType(PacketType::NORMAL);
    ddraHeader->setChunkLength(B(20));
    pkt->insertAtFront(ddraHeader);
}

void DDRARouting::wrapUpPacket(inet::Packet *pkt) {
    Enter_Method("wrapUpPacket");

    if (pkt->getTag<routing::CstRoutingTag>()->getType() == routing::CstPacketType::NORMAL) {
        auto header = pkt->removeAtFront<DDRARoutingHeader>();
    }
}

void DDRARouting::handlePacket(inet::Packet *pkt) {
    Enter_Method("handlePacket");

    auto header = pkt->peekAtFront<DDRARoutingHeader>();
    int dstGs = header->getDstGs();

    if (header->getType() == PacketType::NORMAL) {
        auto forwardingTable = static_cast<ForwardingTable *>(sat->getSubmodule("forwardingTable"));
        try {
            ISLDirection dir = forwardingTable->getNextHop(dstGs);
            if (dir == ISLDirection::GROUNDLINK) {
                sender->sendMessage(pkt, dir, false, dstGs);
            } else {
                sender->sendMessage(pkt, dir, false, -1);
            }
        } catch (const routing::core::NoSuchRouteException &nsre) {
            sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
        }
    } else {
        handleControlPacket(header);
        delete pkt;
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

        // recalculate routing table
        calculateRoutingTable();
        dynamicRoutesCreated = true;

        // debug logs
        EV_DEBUG << "Satellite " << satId << " received congested notification from " << srcSat << endl;
        EV_DEBUG << " -> " << satId << "'s known congested sats: " << flora::core::utils::set::toString(congestedSats.begin(), congestedSats.end()) << endl;
    } else if (header->getType() == PacketType::FAILURE) {
        int targetSat = header->getFailureTarget();
        ASSERT(targetSat != -1);

        EV_DEBUG << satId << " received that " << srcSat << " has no longer a connection to " << targetSat << endl;

        // recalculate routing table
        calculateRoutingTable();
        dynamicRoutesCreated = true;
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
            error("Unexpected value in SendOnTag");
        } break;
        default:
            break;
    }

    if (dropId != -1) {
        failedLinks[satId].insert(dropId);

        // update routing table
        calculateRoutingTable();
        dynamicRoutesCreated = true;

        // broadcast to neighbor satellites
        createControlPacket(PacketType::FAILURE, dropId);
        // inet::Packet *controlPacket = createControlPacket(PacketType::FAILURE, dropId);
        // broadcastPacket(controlPacket);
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

// void DDRARouting::broadcastPacket(inet::Packet *pkt) {
//     // satellites
//     if (sat->hasLeftSat() && leftDrops < 3) {
//         sender->sendMessage(pkt->dup(), ISLDirection::LEFT, true);
//     }
//     if (sat->hasUpSat() && upDrops < 3) {
//         sender->sendMessage(pkt->dup(), ISLDirection::UP, true);
//     }
//     if (sat->hasRightSat() && rightDrops < 3) {
//         sender->sendMessage(pkt->dup(), ISLDirection::RIGHT, true);
//     }
//     if (sat->hasDownSat() && downDrops < 3) {
//         sender->sendMessage(pkt->dup(), ISLDirection::DOWN, true);
//     }

//     // groundstations
//     int numGs = topologyControl->getNumberOfGroundstations();
//     for (size_t gsId = 0; gsId < numGs; gsId++) {
//         if (getGroundlinkIndex(satId, gsId) != -1) {
//             sender->sendMessage(pkt->dup(), ISLDirection::GROUNDLINK, true, gsId);
//         }
//     }

//     delete pkt;
// }

}  // namespace ddra
}  // namespace routing
}  // namespace flora
