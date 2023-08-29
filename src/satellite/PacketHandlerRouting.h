/*
 * PacketHandlerRouting.h
 *
 *  Created on: Feb 08, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_SATELLITE_PACKETHANDLERROUTING_H_
#define __FLORA_SATELLITE_PACKETHANDLERROUTING_H_

#include <omnetpp.h>

#include <chrono>

#include "SatSendTag_m.h"
#include "core/Utils.h"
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
#include "packetprocessing/DelayPacketTag_m.h"
#include "satellite/DropPacketTag_m.h"
#include "satellite/PacketSender.h"
#include "satellite/ProcessPacketTag_m.h"
#include "satellite/QueueInsertionTimeTag_m.h"
#include "satellite/SatelliteRouting.h"
#include "satellite/SendAtTag_m.h"
#include "topologycontrol/TopologyControlBase.h"

using namespace omnetpp;
using namespace inet::queueing;
using namespace flora::topologycontrol;
using namespace std::chrono;

namespace flora {
namespace satellite {

class PacketHandlerRouting : public ClockUserModuleMixin<ActivePacketSinkBase>, public PacketSender {
   protected:
    SatelliteRouting *parentModule = nullptr;        // cached pointer
    inet::queueing::PacketQueue *queue = nullptr;    // cached pointer
    flora::routing::RoutingBase *routing = nullptr;  // cached pointer
    TopologyControlBase *tc = nullptr;               // cached pointer

    cMessage *procFinishedMsg;

    cPar *processingDelayParameter = nullptr;
    cPar *ackDelayParameter = nullptr;
    int numDroppedPackets = -1;
    int satIndex = -1;
    int maxQueueSize = -1;

    bool isProcessing = false;

   protected:
    // cModule
    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;

    // packet sink
    virtual void collectPacket();

    void processPacket(inet::Packet *pkt);

    // packet handler
    // void broadcastMessage(Packet *pkt);
    cGate *getGate(isldirection::ISLDirection routingResult, int gsId);

   public:
    ~PacketHandlerRouting();
    void sendMessage(Packet *pkt, isldirection::ISLDirection dir, bool silent, int gsId = -1) override;
    void dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) override;

    virtual void handleCanPullPacketChanged(cGate *gate) override;
    virtual void handlePullPacketProcessed(Packet *packet, cGate *gate, bool successful) override;

    const char *resolveDirective(char directive) const override;

    inline int getSatId() {
        return satIndex;
    }
};

}  // namespace satellite
}  // namespace flora

#endif  // __FLORA_SATELLITE_PACKETHANDLERROUTING_H_
