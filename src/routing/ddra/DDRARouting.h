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

#include "DDRARoutingHeader_m.h"
#include "FailedLink.h"
#include "core/utils/SetUtils.h"
#include "core/utils/VectorUtils.h"
#include "inet/common/clock/ClockUserModuleMixin.h"
#include "inet/common/packet/Packet.h"
#include "routing/ForwardingTable.h"
#include "routing/RoutingBase.h"
#include "routing/SendOnTag_m.h"
#include "routing/core/DijkstraShortestPath.h"

namespace flora {
namespace routing {
namespace ddra {

class DDRARouting : public ClockUserModuleMixin<RoutingBase> {
   protected:
    int broadcastId = 0;
    int queueThreshold = -1;
    double timeSliceInterval = -1;
    ClockEvent *timeSliceTimer = nullptr;

    // state
    int leftDrops = 0;
    int upDrops = 0;
    int rightDrops = 0;
    int downDrops = 0;

    // dynamic state
    bool congestedMsgSent = false;
    std::vector<std::vector<int>> costMatrix;

    std::set<int> congestedSats;
    std::vector<FailedLink> failedLinks;

   public:
    virtual void handleTopologyChange() override;
    virtual void preparePacket(inet::Packet *pkt) override;
    virtual void wrapUpPacket(inet::Packet *pkt) override;
    virtual void handlePacket(inet::Packet *pkt) override;
    virtual void handlePacketDrop(inet::Packet *pkt, inet::PacketDropReason reason) override;
    virtual void handleQueueSize(int queueSize, int maxQueueSize) override;
    virtual void handleMaxHopsReached(inet::Packet *pkt) override;

   protected:
    void initialize(int stage) override;
    void handleMessage(cMessage *msg) override;
    // inet::Packet *createControlPacket(PacketType type, int failureTargetSat = -1);
    void createControlPacket(PacketType type, int failureTargetSat = -1);
    void handleControlPacket(inet::Ptr<const flora::routing::ddra::DDRARoutingHeader> header);
    // void broadcastPacket(inet::Packet *pkt);

    bool assignRoute(inet::Packet *pkt, const std::set<int> &pSats);
    void applyDynamicRoutes();
};

}  // namespace ddra
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DDRAROUTING_H_
