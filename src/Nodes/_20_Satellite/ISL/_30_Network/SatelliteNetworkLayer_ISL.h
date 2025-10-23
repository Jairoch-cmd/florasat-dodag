/*
 * SatelliteNetworkLayer_ISL.h
 *
 *  Created on: Oct 20, 2025
 *      Author: root
 */

#ifndef NODES__20_SATELLITE_ISL__30_NETWORK_SATELLITENETWORKLAYER_ISL_H_
#define NODES__20_SATELLITE_ISL__30_NETWORK_SATELLITENETWORKLAYER_ISL_H_

#include <omnetpp.h>
#include <chrono>
#include "Global/Utilities/Utils.h"
#include "inet/common/INETDefs.h"
#include "inet/common/Simsignals.h"
#include "inet/common/TimeTag.h"
#include "inet/common/clock/ClockUserModuleMixin.h"
#include "inet/queueing/base/ActivePacketSinkBase.h"
#include "inet/queueing/queue/PacketQueue.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/SignalTag_m.h"
#include "Nodes/_20_Satellite/_60_Mobility/Sat_Mob_NoradA.h"
#include "Nodes/_20_Satellite/_30_Network/Sat_Net_PacketSender.h"

//#include "satellite/DropPacketTag_m.h"
#include "Nodes/_20_Satellite/_30_Network/Sat_Net_DropPacketTag_m.h"

//#include "satellite/PacketSender.h"
#include "Nodes/_20_Satellite/_30_Network/Sat_Net_ProcessPacketTag_m.h"
//#include "satellite/ProcessPacketTag_m.h"

//#include "satellite/QueueInsertionTimeTag_m.h"
#include "Nodes/_20_Satellite/_30_Network/Sat_Net_QueueInsertionTimeTag_m.h"

//#include "satellite/SatelliteRouting.h"
#include "Nodes/_20_Satellite/_30_Network/Sat_Net_SendAtTag_m.h"

using namespace omnetpp;
using namespace inet::queueing;
using namespace std::chrono;
using namespace inet;
using namespace core;

namespace satellite{

class SatelliteNetworkLayer_ISL : public ClockUserModuleMixin<ActivePacketSinkBase>, public Sat_Net_PacketSender {
    protected:
     SatelliteNetworkLayer_ISL *parentModule             = nullptr;  // cached pointer
     inet::queueing::PacketQueue *queue         = nullptr;  // cached pointer
     ////////flora::routing::RoutingBase *routing       = nullptr;  // cached pointer
     ////////TopologyControlBase *tc                    = nullptr;  // cached pointer
     ////////statistics::PacketRecorder *packetRecorder = nullptr;

     cMessage *procFinishedMsg;

     cPar *processingDelayParameter = nullptr;
     cPar *ackDelayParameter        = nullptr;
     int numDroppedPackets          = -1;
     int satIndex                   = -1;
     int maxQueueSize               = -1;
     bool isProcessing              = false;

     bool discard = false;

     // statistics
     int numDropped  = 0;
     cOutVector numDroppedVector;

     // Vector for messages or repetitions
     cOutVector* allGenerationDelayVector = nullptr;    // Combined vector for all nodes
     cOutVector* allRepGenerationDelayVector = nullptr;    // Combined vector for all nodes' repetitions
     // Fixed loss rate (0.0 to 1.0)
     double fixedLossRate;                           // Probability of packet loss


     bool isTransmittingNic = false;

     bool isNic = false;

     ////////MacProtocolType protocol;
     bool connectToGroundByNic = false;

    protected:
     // cModule
     virtual void initialize(int stage) override;
     virtual void handleMessage(cMessage *msg) override;

     // packet sink
     virtual void collectPacket();
     void processPacket(inet::Packet *pkt);
     cGate *getGate(isldirection::ISLDirection routingResult, int gsId);
     void processLoraMACPacket(Packet *pk);

    public:
     ~SatelliteNetworkLayer_ISL();
     virtual void finish() override;

     void sendMessage(Packet *pkt, isldirection::ISLDirection dir, bool silent, int gsId = -1) override;
     void dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) override;

     virtual void handleCanPullPacketChanged(cGate *gate) override;
     virtual void handlePullPacketProcessed(Packet *packet, cGate *gate, bool successful) override;
     const char *resolveDirective(char directive) const override;

     inline int getSatId() {
         return satIndex;
     }
};

}


#endif /* NODES__20_SATELLITE_ISL__30_NETWORK_SATELLITENETWORKLAYER_ISL_H_ */
