/*
 * PacketGenerator.h
 *
 *  Created on: Feb 08, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_GROUND_PACKETGENERATOR_H_
#define __FLORA_GROUND_PACKETGENERATOR_H_

#include <omnetpp.h>

#include "core/Utils.h"
#include "ground/PacketGeneratorBase.h"
#include "inet/common/INETDefs.h"
#include "inet/common/ModuleAccess.h"
#include "inet/common/Simsignals.h"
#include "inet/common/TimeTag.h"
#include "inet/common/packet/Message.h"
#include "inet/common/packet/Packet.h"
#include "inet/linklayer/common/InterfaceTag_m.h"
#include "inet/networklayer/contract/INetfilter.h"
#include "inet/networklayer/ipv4/Ipv4Header_m.h"
#include "inet/queueing/base/ActivePacketSinkBase.h"
#include "networklayer/ConstellationRoutingTable.h"
#include "routing/CstRoutingTag_m.h"
#include "routing/ReceivedOnTag_m.h"
#include "routing/RoutingBaseGs.h"
#include "routing/SendOnTag_m.h"
#include "routing/core/DijkstraShortestPath.h"
#include "routing/core/NoSuchRouteException.h"
#include "core/utils/SetUtils.h"
#include "satellite/SendAtTag_m.h"
#include "satellite/QueueInsertionTimeTag_m.h"
#include "satellite/DropPacketTag_m.h"
#include "statistics/PacketRecorder.h"
#include "topologycontrol/TopologyControlBase.h"
#include "core/Timer.h"

using namespace omnetpp;
using namespace inet;

namespace flora {

class PacketGenerator : public cSimpleModule {
   protected:
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void initialize(int stage) override;
    virtual void finish() override;
    virtual void handleMessage(cMessage *msg) override;

    void handleSatelliteLinkPacket(inet::Packet *pkt);
    void handleTransportInPacket(inet::Packet *pkt);
    void handleSelfMessage(inet::Packet *pkt);

    void encapsulate(Packet *packet, int dstGs);
    void decapsulate(Packet *packet);

   protected:
    // stored ptr
    ground::GroundStationRoutingBase *parentModule = nullptr;
    topologycontrol::TopologyControlBase *topologycontrol = nullptr;
    routing::RoutingBaseGs *routingModule = nullptr;
    networklayer::ConstellationRoutingTable *routingTable = nullptr;
    statistics::PacketRecorder *packetRecorder = nullptr;

    // data
    int maxHops = 0;
    int groundStationId;
    int numGroundStations;

    // statistics
    int numDropped = 0;

    int numReceived = 0;
    int numSent = 0;
    B sentBytes = B(0);
    B receivedBytes = B(0);

    cOutVector numDroppedVector;

    cHistogram hopCountStats;
    cOutVector hopCountVector;

    cHistogram e2eDelayStats;
    cOutVector e2eDelayVector;

    cHistogram queueingDelayStats;
    cOutVector queueingDelayVector;

    cHistogram transDelayStats;
    cOutVector transDelayVector;

    cHistogram procDelayStats;
    cOutVector procDelayVector;

    cHistogram propDelayStats;
    cOutVector propDelayVector;
};

}  // namespace flora

#endif  // __FLORA_GROUND_PACKETGENERATOR_H_
