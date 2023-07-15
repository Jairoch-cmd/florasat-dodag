/*
 * DDRARouting.h
 *
 * Created on: Jun 17, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DDRAROUTING_H_
#define __FLORA_ROUTING_DDRAROUTING_H_

#include <omnetpp.h>

#include <vector>

#include "core/utils/SetUtils.h"
#include "core/utils/VectorUtils.h"
#include "inet/common/clock/ClockUserModuleMixin.h"
#include "inet/common/packet/Packet.h"
#include "routing/ForwardingTable.h"
#include "routing/RoutingBase.h"
#include "routing/RoutingHeader_m.h"
#include "routing/SendOnTag_m.h"
#include "routing/core/DijkstraShortestPath.h"
#include "routing/ddra/DDRAProtocolTag_m.h"

namespace flora {
namespace routing {
namespace ddra {

class DDRARouting : public ClockUserModuleMixin<RoutingBase> {
   protected:
    int broadcastId = 0;
    int queueThreshold = -1;
    double timeSliceInterval = -1;
    ClockEvent *timeSliceTimer = nullptr;

    bool congestedMsgSent = false;
    std::set<int> congestedSats = std::set<int>();
    int leftDrops = 0;
    int upDrops = 0;
    int rightDrops = 0;
    int downDrops = 0;

   public:
    void initialize(int stage) override;
    void handleTopologyChange() override;
    void handleMessage(cMessage *msg) override;
    void handleMessage(satellite::PacketSender* sender, inet::Packet *pkt) override;

    void handlePacketDrop(satellite::PacketSender* sender, const inet::Packet *pkt, inet::PacketDropReason reason) override;
    void handleQueueSize(satellite::PacketSender* sender, int queueSize, int maxQueueSize) override;

    ISLDirection routePacket(inet::Ptr<const RoutingHeader> rh) override;

   protected:
    void calculateRoutingTable(std::vector<std::vector<int>> &costMatrix);
    inet::Packet *createTransportPacket(const char *name);
};

}  // namespace ddra
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DDRAROUTING_H_
