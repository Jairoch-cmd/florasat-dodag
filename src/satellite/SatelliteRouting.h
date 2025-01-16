/*
 * SatelliteRouting.h
 *
 *  Created on: Mar 20, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_SATELLITE_SATELLITEROUTING_H_
#define __FLORA_SATELLITE_SATELLITEROUTING_H_

#include <omnetpp.h>

#include "SatelliteRoutingBase.h"
#include "core/FloraSignals.h"
#include "inet/common/INETDefs.h"
#include "inet/common/Simsignals.h"
#include "inet/common/packet/Packet.h"
#include "statistics/PacketRecorder.h"

using namespace omnetpp;
using namespace inet;

namespace flora {
namespace satellite {

class SatelliteRouting : public SatelliteRoutingBase, cListener {
   public:
    virtual void receiveSignal(cComponent *source, simsignal_t signalID, cObject *obj, cObject *details) override;

   protected:
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void finish() override;
    virtual void initialize(int stage) override;

   private:
    void handlePacketDropped(cComponent *source, inet::Packet *pkt, inet::PacketDropDetails *reason);

   private:
    // stored ptr
    statistics::PacketRecorder *packetRecorder;

    uint16_t queueSize = 0;

    // statistics
    long numPacketSent;
    B bytesPacketSent;
    long numPacketReceived;

    long numControlPacketSent;
    B bytesControlPacketSent;
    long numControlPacketReceived;

    long numDroppedMaxHop;
    long numDroppedFullQueue;
    long numDroppedIfDown;
    long numDroppedNoRoute;

    cOutVector droppedMaxHopCountStats;
    cOutVector droppedFullQueueCountStats;
    cOutVector droppedIfDownCountStats;
    cOutVector droppedNoRouteCountStats;
};

}  // namespace satellite
}  // namespace flora

#endif  // __FLORA_SATELLITE_SATELLITEROUTING_H_