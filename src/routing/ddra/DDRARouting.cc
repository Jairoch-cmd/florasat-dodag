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
        congestedSats.clear();
        congestedMsgSent = false;
        leftDrops = 0;
        upDrops = 0;
        rightDrops = 0;
        downDrops = 0;
        // only recalculate if there were dynamic changes
        if (dynamicRoutesCreated == true) {
            int constellationSize = topologyControl->getNumberOfSatellites();
            auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
            calculateRoutingTable(costMatrix);
        }
        dynamicRoutesCreated = false;
        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    }
}

void DDRARouting::handleTopologyChange() {
    Enter_Method("handleTopologyChange");

    auto costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

    calculateRoutingTable(costMatrix);
}

void DDRARouting::calculateRoutingTable(std::vector<std::vector<int>> &costMatrix) {
    auto forwardingTable = static_cast<ForwardingTable *>(sat->getSubmodule("forwardingTable"));
    forwardingTable->clearRoutes();

    // run dijkstra to get shortest path to all satellites
    int sId = sat->getId();
    core::dspa::DijkstraResultFull dijkstraResultFull = core::dspa::runDijkstraFull(costMatrix, sat->getId());
    for (size_t gsId = 0; gsId < topologyControl->getNumberOfGroundstations(); gsId++) {
        auto gs = topologyControl->getGroundstationInfo(gsId);

        // get lastSatellite with shortest distance
        int nearestSat;
        try {
            nearestSat = core::dspa::getNearestId(dijkstraResultFull, gs->getSatellites());
        } catch (const core::UnroutableException &ure) {
            continue;
        }

        // update forwarding table accordingly
        if (nearestSat == sId) {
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
#ifndef NDEBUG
    forwardingTable->printForwardingTable();
#endif
}

void DDRARouting::preparePacket(inet::Packet *pkt) {
    Enter_Method("preparePacket");

    auto cstHeader = pkt->peekAtFront<CstRoutingHeader>();
    auto ddraHeader = makeShared<DDRARoutingHeader>();
    ddraHeader->setSrcSat(sat->getId());
    ddraHeader->setDstGs(cstHeader->getDstGs());
    ddraHeader->setTTL(maxHops);
    ddraHeader->setType(PacketType::NORMAL);
    ddraHeader->setChunkLength(B(20));
    pkt->insertAtFront(ddraHeader);
}

void DDRARouting::wrapUpPacket(inet::Packet *pkt) {
    Enter_Method("wrapUpPacket");

    auto header = pkt->removeAtFront<DDRARoutingHeader>();
    // TODO: Record remaining hops
}

void DDRARouting::handlePacket(satellite::PacketSender *sender, inet::Packet *pkt) {
    Enter_Method("handlePacket");

    auto header = pkt->removeAtFront<DDRARoutingHeader>();
    int srcSat = header->getSrcSat();
    int targetSat = header->getFailureTarget();
    int dstGs = header->getDstGs();
    int ttl = header->getTTL() - 1;
    header->setTTL(ttl);
    pkt->insertAtFront(header);

    if (header->getType() == PacketType::NORMAL) {
        auto forwardingTable = static_cast<ForwardingTable *>(sat->getSubmodule("forwardingTable"));
        try {
            ISLDirection dir = forwardingTable->getNextHop(dstGs);
            if (dir == ISLDirection::GROUNDLINK) {
                sender->sendMessage(pkt, dir, false, dstGs);
            } else if (ttl <= 0) {
                sender->dropPacket(pkt, PacketDropReason::HOP_LIMIT_REACHED, false);
            } else {
                sender->sendMessage(pkt, dir, false, -1);
            }
        } catch (const routing::core::NoSuchRouteException &nsre) {
            sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
        }
    } else if (header->getType() == PacketType::CONGESTED) {
        // update state of satellite
        EV << "Satellite " << sat->getId() << " received congested notification from " << srcSat << endl;
        congestedSats.emplace(srcSat);
        EV << " -> " << sat->getId() << "'s known congested sats: " << flora::core::utils::set::toString(congestedSats.begin(), congestedSats.end()) << endl;

        auto costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

        // update routing table
        for (int id : congestedSats) {
            costMatrix[sat->getId()][id] = INT_MAX;
        }
        calculateRoutingTable(costMatrix);
        dynamicRoutesCreated = true;
    } else if (header->getType() == PacketType::FAILURE) {
        EV << sat->getId() << " received that " << srcSat << " has no longer a connection to " << targetSat << endl;

        auto costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

        // update routing table
        for (int id : congestedSats) {
            costMatrix[srcSat][targetSat] = INT_MAX;
        }
        calculateRoutingTable(costMatrix);
        dynamicRoutesCreated = true;
    }
}

void DDRARouting::handlePacketDrop(satellite::PacketSender *sender, const Packet *pkt, PacketDropReason reason) {
    Enter_Method("handlePacketDrop");
    if (reason != PacketDropReason::INTERFACE_DOWN) {
        return;
    }

    int satId = sat->getId();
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
        // update routing table
        int constellationSize = topologyControl->getNumberOfSatellites();
        auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
        costMatrix[satId][dropId] = INT_MAX;
        calculateRoutingTable(costMatrix);

        // broadcast to neighbor satellites
        inet::Packet *controlPacket = createControlPacket(PacketType::FAILURE, dropId);
        broadcastPacket(sender, controlPacket);
    }
}

void DDRARouting::handleQueueSize(satellite::PacketSender *sender, int queueSize, int maxQueueSize) {
    Enter_Method("handleQueueSize");
    int satId = sat->getId();

    if (queueSize > queueThreshold && !congestedMsgSent) {
        congestedMsgSent = true;
        inet::Packet *controlPacket = createControlPacket(PacketType::CONGESTED);
        broadcastPacket(sender, controlPacket);
    } else if (queueSize < queueThreshold && congestedMsgSent) {
        congestedMsgSent = false;
    }
}

inet::Packet *DDRARouting::createControlPacket(PacketType type, int failureTargetSat) {
    if (type == PacketType::NORMAL)
        error("DDRARouting::createControlPacket: PacketType normal not allowed!");

    const char *name = nullptr;
    if (type == PacketType::CONGESTED) {
        name = "DDRA-CONGESTED";
    } else if (type == PacketType::FAILURE) {
        name = "DDRA-FAILURE";
    }

    auto dataPacket = new Packet(name);  // create new packet with data
    auto header = makeShared<DDRARoutingHeader>();
    header->setSrcSat(sat->getId());
    header->setTTL(1);
    header->setDstGs(-1);
    header->setType(type);
    header->setFailureTarget(failureTargetSat);
    header->setChunkLength(B(20));
    dataPacket->insertAtFront(header);
    return dataPacket;
}

void DDRARouting::broadcastPacket(satellite::PacketSender *sender, inet::Packet *pkt) {
    if (sat->hasLeftSat() && leftDrops < 3) {
        sender->sendMessage(pkt->dup(), ISLDirection::LEFT, true);
    }
    if (sat->hasUpSat() && upDrops < 3) {
        sender->sendMessage(pkt->dup(), ISLDirection::UP, true);
    }
    if (sat->hasRightSat() && rightDrops < 3) {
        sender->sendMessage(pkt->dup(), ISLDirection::RIGHT, true);
    }
    if (sat->hasDownSat() && downDrops < 3) {
        sender->sendMessage(pkt->dup(), ISLDirection::DOWN, true);
    }
    delete pkt;
}

}  // namespace ddra
}  // namespace routing
}  // namespace flora
