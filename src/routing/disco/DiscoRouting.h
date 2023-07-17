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

#include "DiscoRoutingHeader_m.h"
#include "core/utils/VectorUtils.h"
#include "inet/common/packet/Packet.h"
#include "routing/ForwardingTable.h"
#include "routing/RoutingBase.h"
#include "routing/core/MinHopCount.h"

namespace flora {
namespace routing {

class DiscoRouting : public RoutingBase {
   protected:
    int broadcastId = 0;
    std::vector<int> discoRouteA2A(const core::MinHopsRes& minHops, const topologycontrol::TopologyControlBase* tC, int src, int dst);
    std::vector<int> discoRouteA2D(const core::MinHopsRes& minHops, const topologycontrol::TopologyControlBase* tC, int src, int dst);

   public:
    virtual void handleTopologyChange() override;
    void preparePacket(inet::Packet* pkt) override;
    void wrapUpPacket(inet::Packet* pkt) override;
    void handlePacket(satellite::PacketSender* sender, inet::Packet* pkt) override;
};

}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DISCOROUTING_H_
