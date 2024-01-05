/*
 * DiscoRouting.h
 *
 * Created on: Jun 11, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DISCOROUTING_H_
#define __FLORA_ROUTING_DISCOROUTING_H_

#include <omnetpp.h>

#include <vector>

#include "core/utils/VectorUtils.h"
#include "inet/common/packet/Packet.h"
#include "routing/ForwardingTable.h"
#include "routing/RoutingBase.h"
#include "routing/core/MinHopCount.h"
#include "routing/disco/DiscoHeader_m.h"

namespace flora {
namespace routing {
namespace disco {

class DiscoRouting : public RoutingBase {
   protected:
    int broadcastId = 0;
    std::vector<int> discoRouteA2A(const core::MinHopsRes& minHops, int dst);
    std::vector<int> discoRouteA2D(const core::MinHopsRes& minHops, int dst);

    int max_minhops = 0;

   public:
    virtual void preparePacket(inet::Packet* pkt) override;
    virtual void handlePacket(inet::Packet* pkt) override;
};

}  // namespace disco
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DISCOROUTING_H_
