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

class DSPRRouting : public RoutingBase {
   public:
    virtual void handleTopologyChange() override;
    void preparePacket(inet::Packet* pkt) override;
    void wrapUpPacket(inet::Packet* pkt) override;
    void handlePacket(satellite::PacketSender* sender, inet::Packet* pkt) override;
};

}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DSPRROUTING_H_
