/*
 * RoutingBase.h
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_ROUTINGBASE_H_
#define __FLORA_ROUTING_ROUTINGBASE_H_

#include <omnetpp.h>

#include <vector>

#include "core/Utils.h"
#include "core/utils/VectorUtils.h"
#include "inet/common/TimeTag.h"
#include "inet/common/packet/Packet.h"
#include "routing/CstRoutingTag_m.h"
#include "routing/core/DijkstraShortestPath.h"
#include "routing/core/UnroutableException.h"
#include "satellite/PacketSender.h"
#include "satellite/ProcessPacketTag_m.h"
#include "satellite/SatelliteRouting.h"
#include "topologycontrol/TopologyControlBase.h"

namespace flora {
namespace routing {

using namespace omnetpp;
using namespace inet;
using namespace isldirection;

class RoutingBase : public cSimpleModule {
   protected:
    topologycontrol::TopologyControlBase *topologyControl = nullptr;
    SatelliteRouting *sat = nullptr;
    PacketSender *sender = nullptr;

    int satId = -1;

   public:
    /**
     * Handler that is called on all pre-plannable topology changes.
     * E.g., is not called if ISL connection does no longer work.
     * Can be used to simulate preplanned data.
     *
     * -> Base implementation is intentionally blank.
     *
     * @param topologyChanges indicates whether a time slice has ended or actual changes to topology occurred.
     *
     */
    virtual void handleTopologyChange(bool topologyChanges){};

    /**
     * Called after satellite received packet from ground station.
     */
    virtual void preparePacket(inet::Packet *pkt){};

    /**
     * Called before satellite sends packet to ground station.
     */
    virtual void wrapUpPacket(inet::Packet *pkt){};

    /**
     * Handler for packets and messages exchanged between satellites to organize congestion control, etc.
     */
    virtual void handlePacket(inet::Packet *pkt) = 0;

    /**
     * Handler called if the packet hops has reached 0.
     */
    virtual void handleMaxHopsReached(inet::Packet *pkt);

    /**
     * Handler called if the packet handler drops a packet.
     *
     * -> Base implementation is intentionally blank, as not all algorithms are dynamic.
     */
    virtual void handlePacketDrop(inet::Packet *pkt, inet::PacketDropReason reason){};

    /**
     * Handler called if satellites enqueues a packet. Is called with the current queueSize.
     *
     * -> Base implementation is intentionally blank, as not all algorithms are dynamic.
     */
    virtual void handleQueueSize(int queueSize, int maxQueueSize){};

    /** @brief Returns the index of a groundlink inside the groundlink gate vector.*/
    int getGroundlinkIndex(int satelliteId, int groundstationId);

    /**
     * Creates the base of a packet used to control protocol orchestration.
     */
    inet::Packet *createControlPacketBase(const char *name, int dstSat, int dstGs, int ttl = 1);

   protected:
    int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void initialize(int stage) override;

    /**
     * Handler for omnetpp self messages.
     *
     * -> Base implementation is not required and unimplemented.
     */
    virtual void handleMessage(cMessage *msg) override {
        error("Unimplemented");
    };

    std::set<int> const &getConnectedSatellites(int groundStationId) const;
};

}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_ROUTINGBASE_H_
