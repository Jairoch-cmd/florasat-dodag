/*
 * DsprRouting.h
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DSPRROUTING_H_
#define __FLORA_ROUTING_DSPRROUTING_H_

#include <omnetpp.h>

#include <vector>

#include "DSPRRoutingHeader_m.h"
#include "core/utils/VectorUtils.h"
#include "inet/common/packet/Packet.h"
#include "routing/ForwardingTable.h"
#include "routing/RoutingBase.h"
#include "routing/core/DijkstraShortestPath.h"

namespace flora {
namespace routing {
namespace dspr {

class DSPRRouting : public RoutingBase {
   protected:
    std::vector<std::vector<int>> costMatrix;

   public:
    virtual void handleTopologyChange(bool topologyChanges) override;
    virtual void preparePacket(inet::Packet* pkt) override;
    virtual void wrapUpPacket(inet::Packet* pkt) override;
    virtual void handlePacket(inet::Packet* pkt) override;

   protected:
    bool assignRoute(inet::Packet *pkt, const std::set<int> &pSats);
};

}  // namespace dspr
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DSPRROUTING_H_
