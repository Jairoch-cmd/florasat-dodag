/*
 * DirectedRouting.cc
 *
 * Created on: Jun 11, 2023
 *     Author: Robin Ohs
 */

#include "DirectedRouting.h"

namespace flora {
namespace routing {
namespace directed {

Define_Module(DirectedRouting);

void DirectedRouting::preparePacket(inet::Packet* pkt) {
    Enter_Method("preparePacket");
    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();
    int lastSat = cstHeader->getDstSat();
    if (!assignRoute(pkt, std::set<int>{lastSat})) {
        // if no route was found
        throw routing::core::NoSuchRouteException(cstHeader->getDstGs());
    }
}

void DirectedRouting::wrapUpPacket(inet::Packet* pkt) {
    Enter_Method("wrapUpPacket");
    pkt->removeAtFront<DirectedRoutingHeader>();
}

void DirectedRouting::handlePacket(inet::Packet* pkt) {
    Enter_Method("handlePacket");
    auto header = pkt->removeAtFront<DirectedRoutingHeader>();
    int dstGs = header->getDstGs();
    int routeLength = header->getRouteArraySize();
    int hop = header->getHop();
    header->setHop(hop + 1);
    pkt->insertAtFront(header);

    // EV << "We are at hop " << hop << " the route is " << routeLength << " long" << endl;
    // EV << "Next hops: ";
    // for (size_t i = 0; i < routeLength; i++) {
    //     EV << header->getRoute(i) << ",";
    // }
    // EV << endl;

    if (hop >= routeLength) {
        // check if connected to destination gs
        if (getGroundlinkIndex(satId, dstGs) != -1) {
            sender->sendMessage(pkt, isldirection::ISLDirection::GROUNDLINK, false, dstGs);
        } else {
            EV_DEBUG << "Route expired. Reroute..." << endl;
            std::set<int> sats = topologyControl->getGroundstationInfo(dstGs)->getSatellites();
            pkt->removeAtFront<DirectedRoutingHeader>();
            if (assignRoute(pkt, sats)) {
                handlePacket(pkt);
            } else {
                sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
            }
        }
    } else {
        int nextSatId = header->getRoute(hop);
        EV_DEBUG << "Next Hop: " << nextSatId << endl;
        if (sat->hasLeftSat() && sat->getLeftSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::LEFT, false, -1);
        } else if (sat->hasUpSat() && sat->getUpSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::UP, false, -1);
        } else if (sat->hasRightSat() && sat->getRightSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::RIGHT, false, -1);
        } else if (sat->hasDownSat() && sat->getDownSatId() == nextSatId) {
            sender->sendMessage(pkt, ISLDirection::DOWN, false, -1);
        } else {
            EV_DEBUG << "Route expired. Reroute..." << endl;
            std::set<int> sats = topologyControl->getGroundstationInfo(dstGs)->getSatellites();
            pkt->removeAtFront<DirectedRoutingHeader>();
            if (assignRoute(pkt, sats)) {
                handlePacket(pkt);
            } else {
                sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
            }
        }
    }
}

std::vector<int> DirectedRouting::calculateRoute(int dstSatId) {
    Enter_Method("calculateRoute");
    SatelliteRoutingBase* dst = topologyControl->getSatellite(dstSatId);

    std::priority_queue<Node> open;
    std::unordered_map<int, Node> closed;

    // add initial node
    Node start = Node();
    start.id = satId;
    start.distance = manhattanDistance(sat, dst);
    open.push(start);

    EV_DEBUG << "Adding start node " << satId << endl;

    while (!open.empty()) {
        Node currentNode = open.top();
        EV_DEBUG
            << "ID: " << currentNode.id << ";"
            << "Dist: " << currentNode.distance << ";"
            << "Prev: " << currentNode.prev << ";"
            << endl;

        open.pop();
        closed.emplace(currentNode.id, currentNode);

        if (currentNode.id == dstSatId) {
            // destination found
            EV_DEBUG << "Current node is destination " << dstSatId << endl;
            break;
        }

        SatelliteRoutingBase* nodeSat = topologyControl->getSatellite(currentNode.id);
        std::set<int> openNeighbors = getOpenNeighborsList(closed, nodeSat);

        for (int nId : openNeighbors) {
            SatelliteRoutingBase* nodeSat = topologyControl->getSatellite(nId);
            Node newNode = Node();
            newNode.id = nId;
            newNode.prev = currentNode.id;
            newNode.distance = manhattanDistance(nodeSat, dst);

            open.push(newNode);
        }
    }

    // reconstruct route
    std::vector<int> path = constructPath(closed, dstSatId);
    return path;
}

std::vector<int> DirectedRouting::constructPath(std::unordered_map<int, Node>& closed, int dstNode) {
    Enter_Method("constructPath");
    std::deque<int> path;
    path.push_back(dstNode);
    int it = dstNode;
    while (it != satId) {
        it = closed[it].prev;
        if (it == -1) {
            return std::vector<int>();
        }
        path.push_front(it);
    }
    std::vector<int> v(path.begin(), path.end());

    int size = v.size();
    if(size > max) {
        max = size;
        EV << "New max Route: " << size << " hops" << endl;
    }
    return v;
}

std::set<int> DirectedRouting::getOpenNeighborsList(const std::unordered_map<int, Node>& closed, const SatelliteRoutingBase* nodeSat) {
    Enter_Method("getOpenNeighborsList");
    std::set<int> neighbors;
    if (nodeSat->hasLeftSat()) {
        int satId = nodeSat->getLeftSatId();
        if (closed.find(satId) == closed.end()) {
            neighbors.emplace(satId);
        }
    }
    if (nodeSat->hasUpSat()) {
        int satId = nodeSat->getUpSatId();
        if (closed.find(satId) == closed.end()) {
            neighbors.emplace(satId);
        }
    }
    if (nodeSat->hasRightSat()) {
        int satId = nodeSat->getRightSatId();
        if (closed.find(satId) == closed.end()) {
            neighbors.emplace(satId);
        }
    }
    if (nodeSat->hasDownSat()) {
        int satId = nodeSat->getDownSatId();
        if (closed.find(satId) == closed.end()) {
            neighbors.emplace(satId);
        }
    }
    return neighbors;
}

int DirectedRouting::manhattanDistance(SatelliteRoutingBase* src, SatelliteRoutingBase* dst) {
    Enter_Method("manhattanDistance");
    if (src->getId() == dst->getId()) {
        return 0;
    }

    int gridHeight = topologyControl->getSatsPerPlane();

    int firstPosX = src->getPlane();
    int firstPosY = src->getNumberInPlane();

    int otherPosX = dst->getPlane();
    int otherPosY = dst->getNumberInPlane();

    // naive distance without ability to move from one side to other side
    int distance1 = abs(firstPosX - otherPosX) + abs(firstPosY - otherPosY);

    int lastSatInPlane = gridHeight - 1;
    int hopsToLastSatInPlane = lastSatInPlane - firstPosY;  // height =4; lastSatInPlane =3; (3) - 3 = 0; 3 - 0 = 2
    int hopsToFirstSatInPlane = firstPosY;
    int distance2 = INT_MAX;
    int distance3 = INT_MAX;
    if (hopsToLastSatInPlane > hopsToFirstSatInPlane) {  // equal case is the same hops
        // we are closer to lastSatInPlane
        distance2 = abs(firstPosX - otherPosX) + abs(0 - otherPosY) + hopsToLastSatInPlane + 1;
    } else {
        // we are closer to firstSatInPlane
        distance3 = abs(firstPosX - otherPosX) + abs(lastSatInPlane - otherPosY) + hopsToFirstSatInPlane + 1;
    }

    return std::max(std::min(distance1, std::min(distance2, distance3)), 0);
}

bool DirectedRouting::assignRoute(inet::Packet* pkt, std::set<int> pSats) {
    Enter_Method("assignRoute");
    auto cstHeader = pkt->getTag<routing::CstRoutingTag>();

    if (pSats.empty()) {
        return false;
    }

    // calculate new dst sat
    int newDstSat = -1;
    int minDistance = INT_MAX;
    for (int pDstSat : pSats) {
        SatelliteRoutingBase* dst = topologyControl->getSatellite(pDstSat);
        int distance = manhattanDistance(sat, dst);
        if (distance < minDistance) {
            newDstSat = pDstSat;
            minDistance = distance;
        }
    }
    // calculate new route
    EV_DEBUG << "Calculate route " << satId << "->" << newDstSat << endl;
    std::vector<int> route = calculateRoute(newDstSat);
    if (route.empty()) {
        EV_DEBUG << "Calculated route is empty..." << endl;
        return false;
    }

    for (auto i : route) {
        EV_DEBUG << i << ",";
    }
    EV_DEBUG << endl;

    // get header
    auto directedHeader = makeShared<DirectedRoutingHeader>();

    // set header fields
    directedHeader->setDstSat(newDstSat);
    directedHeader->setDstGs(cstHeader->getDstGs());
    directedHeader->setChunkLength(B(45));
    int pathLength = std::max(route.size() - 1, (size_t)0);
    EV_DEBUG << "Calculated route:" << endl;
    directedHeader->setRouteArraySize(pathLength);
    for (size_t i = 0; i < pathLength; i++) {
        directedHeader->setRoute(i, route[i + 1]);
        EV_DEBUG << route[i + 1] << ",";
    }
    EV_DEBUG << endl;
    pkt->insertAtFront(directedHeader);

    return true;
}

}  // namespace directed
}  // namespace routing
}  // namespace flora
