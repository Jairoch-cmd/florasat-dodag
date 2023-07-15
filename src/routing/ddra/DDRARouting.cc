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
        int constellationSize = topologyControl->getNumberOfSatellites();
        auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
        congestedSats.clear();
        congestedMsgSent = false;
        leftDrops = 0;
        upDrops = 0;
        rightDrops = 0;
        downDrops = 0;
        calculateRoutingTable(costMatrix);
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

ISLDirection DDRARouting::routePacket(inet::Ptr<const RoutingHeader> rh) {
    Enter_Method("routePacket");
    auto forwardingTable = static_cast<ForwardingTable *>(sat->getSubmodule("forwardingTable"));
    return forwardingTable->getNextHop(rh->getDstGs());
}

void DDRARouting::handleMessage(satellite::PacketSender* sender, inet::Packet *pkt) {
    Enter_Method("handleMessage");
    int satId = sat->getId();

    auto costMatrix = core::dspa::buildShortestPathCostMatrix(topologyControl->getNumberOfSatellites(), topologyControl->getSatellites());

    if (strcmp(pkt->getName(), "DDRA-CONGESTED") == 0) {
        // update state of satellite
        int congestedSatId = pkt->peekAtFront<RoutingHeader>()->getSrcSat();
        EV << "Satellite " << satId << " received congested notification from " << congestedSatId << endl;
        congestedSats.emplace(congestedSatId);
        EV << " -> " << satId << "'s known congested sats: " << flora::core::utils::set::toString(congestedSats.begin(), congestedSats.end()) << endl;

        // update routing table
        for (int id : congestedSats) {
            costMatrix[satId][id] = INT_MAX;
        }
        calculateRoutingTable(costMatrix);
    } else if (strcmp(pkt->getName(), "DDRA-LINK-FAILURE") == 0) {
        auto tag = pkt->getTag<DDRAProtocolTag>();
        int src = tag->getSrc();
        int dst = tag->getDst();

        EV << satId << " received that " << src << " has no longer a connection to " << dst << endl;

        // update routing table
        costMatrix[src][dst] = INT_MAX;
        calculateRoutingTable(costMatrix);
    } else {
        error("unhandled message");
    }
}

void DDRARouting::handlePacketDrop(satellite::PacketSender* sender, const Packet *pkt, PacketDropReason reason) {
    Enter_Method("handlePacketDrop");
    int satId = sat->getId();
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
        // update routing table
        int constellationSize = topologyControl->getNumberOfSatellites();
        auto costMatrix = core::dspa::buildShortestPathCostMatrix(constellationSize, topologyControl->getSatellites());
        costMatrix[satId][dropId] = INT_MAX;
        calculateRoutingTable(costMatrix);

        inet::Packet *pkt = createTransportPacket("DDRA-LINK-FAILURE");
        auto tag = pkt->addTag<DDRAProtocolTag>();
        tag->setSrc(satId);
        tag->setDst(dropId);
        sender->sendMessage(pkt);
    }
}

void DDRARouting::handleQueueSize(satellite::PacketSender* sender, int queueSize, int maxQueueSize) {
    Enter_Method("handleQueueSize");
    int satId = sat->getId();

    if (queueSize > queueThreshold && !congestedMsgSent) {
        congestedMsgSent = true;
        inet::Packet *transportPacket = createTransportPacket("DDRA-CONGESTED");
        sender->sendMessage(transportPacket);
    } else if (queueSize < queueThreshold && congestedMsgSent) {
        congestedMsgSent = false;
    }
}

inet::Packet *DDRARouting::createTransportPacket(const char *name) {
    // create header for pkt
    auto data = makeShared<ByteCountChunk>(B(1000));
    auto dataPacket = new Packet(name, data);  // create new packet with data
    auto header = makeShared<RoutingHeader>();
    header->setTos(ToS::HIGH);
    header->setType(Type::SBroadcast);
    header->setIdent(broadcastId);
    broadcastId++;
    header->setTTL(1);
    header->setSrcGs(-1);
    header->setDstGs(-1);
    header->setSrcSat(sat->getId());
    header->setDstSat(-1);
    header->setChunkLength(B(20));
    header->setTotalLength(dataPacket->getTotalLength() + B(20));
    dataPacket->insertAtFront(header);
    return dataPacket;
}

}  // namespace ddra
}  // namespace routing
}  // namespace flora
