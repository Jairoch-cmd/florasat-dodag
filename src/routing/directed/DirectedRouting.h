/*
 * DirectedRouting.h
 *
 * Created on: Jun 11, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DIRECTEDROUTING_H_
#define __FLORA_ROUTING_DIRECTEDROUTING_H_

#include <omnetpp.h>

#include <queue>
#include <unordered_set>
#include <vector>

#include "DirectedRoutingHeader_m.h"
#include "core/utils/VectorUtils.h"
#include "inet/common/packet/Packet.h"
#include "routing/ForwardingTable.h"
#include "routing/RoutingBase.h"
#include "routing/core/MinHopCount.h"

namespace flora {
namespace routing {
namespace directed {

using namespace flora::core::utils;

struct Node {
    int id;
    int distance = INT_MAX;
    int prev = -1;

    Node() {}

    Node(const Node& other) {
        id = other.id;
        distance = other.distance;
        prev = other.prev;
    }

    bool operator<(const Node& rhs) const {
        return distance > rhs.distance;
    }
};

class DirectedRouting : public RoutingBase {
   public:
    virtual void preparePacket(inet::Packet* pkt) override;
    virtual void wrapUpPacket(inet::Packet* pkt) override;
    virtual void handlePacket(inet::Packet* pkt) override;

   protected:
    std::vector<int> calculateRoute(int dstSatId);
    std::vector<int> constructPath(std::unordered_map<int, Node>& closed, int dstNode);
    std::set<int> getOpenNeighborsList(const std::unordered_map<int, Node>& closed, const SatelliteRoutingBase* nodeSat);
    int manhattanDistance(SatelliteRoutingBase* src, SatelliteRoutingBase* dst);
    bool assignRoute(inet::Packet* pkt, std::set<int> pSats);

    int max = 0;
};

}  // namespace directed
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DIRECTEDROUTING_H_
