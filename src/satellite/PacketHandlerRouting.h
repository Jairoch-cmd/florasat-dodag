/*
 * PacketHandlerRouting.h
 *
 *  Created on: Feb 08, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_SATELLITE_PACKETHANDLERROUTING_H_
#define __FLORA_SATELLITE_PACKETHANDLERROUTING_H_

#include <omnetpp.h>

#include "inet/common/INETDefs.h"
#include "inet/common/Simsignals.h"
#include "inet/common/TimeTag.h"
#include "inet/common/clock/ClockUserModuleMixin.h"
#include "inet/queueing/base/ActivePacketSinkBase.h"
#include "inet/queueing/queue/PacketQueue.h"
#include "mobility/INorad.h"
#include "mobility/NoradA.h"
#include "routing/CstRoutingTag_m.h"
#include "routing/ReceivedOnTag_m.h"
#include "routing/RoutingBase.h"
#include "routing/SendOnTag_m.h"
#include "routing/core/NoSuchRouteException.h"
#include "satellite/DropPacketTag_m.h"
#include "satellite/PacketSender.h"
#include "satellite/QueueInsertionTimeTag_m.h"
#include "satellite/SatelliteRouting.h"
#include "topologycontrol/TopologyControlBase.h"

using namespace omnetpp;
using namespace inet::queueing;
using namespace flora::topologycontrol;

namespace flora {
namespace satellite {

class PacketHandlerRouting : public ClockUserModuleMixin<ActivePacketSinkBase>, public PacketSender {
   protected:
    SatelliteRouting *parentModule = nullptr;        // cached pointer
    inet::queueing::PacketQueue *queue = nullptr;    // cached pointer
    flora::routing::RoutingBase *routing = nullptr;  // cached pointer
    TopologyControlBase *tc = nullptr;               // cached pointer

    cPar *processingDelayParameter = nullptr;
    cPar *ackDelayParameter = nullptr;
    ClockEvent *collectionTimer = nullptr;
    int numDroppedPackets = -1;
    int satIndex = -1;
    int maxQueueSize = -1;
    double lastProcessingDelay;

   protected:
    // cModule
    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;

    // packet sink
    virtual void scheduleCollectionTimer();
    virtual void collectPacket();

    // packet handler
    // void broadcastMessage(Packet *pkt);
    cGate *getGate(isldirection::ISLDirection routingResult, int gsId);

   public:
    virtual ~PacketHandlerRouting() { cancelAndDeleteClockEvent(collectionTimer); }

    void sendMessage(Packet *sendPkt, isldirection::ISLDirection dir, bool silent, int gsId = -1) override;
    void dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) override;

    virtual void handleCanPullPacketChanged(cGate *gate) override;
    virtual void handlePullPacketProcessed(Packet *packet, cGate *gate, bool successful) override;

    const char *resolveDirective(char directive) const override;

    int getSatId() {
        return satIndex;
    }
};

}  // namespace satellite
}  // namespace flora

#endif  // __FLORA_SATELLITE_PACKETHANDLERROUTING_H_
