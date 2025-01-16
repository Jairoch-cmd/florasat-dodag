/*
 * TagBasedPacketDelayer.h
 *
 *  Created on: Aug 28, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_SATELLITE_PACKETPROCESSING_TAGBASEDPACKETDELAYER_H_
#define __FLORA_SATELLITE_PACKETPROCESSING_TAGBASEDPACKETDELAYER_H_

#include <omnetpp.h>

#include "DelayPacketTag_m.h"
#include "inet/common/packet/Packet.h"
#include "inet/queueing/common/PacketDelayer.h"
#include "satellite/QueueInsertionTimeTag_m.h"

using namespace inet::queueing;
using namespace inet;
using namespace omnetpp;

namespace flora {
namespace satellite {
namespace packetprocessing {

class TagBasedPacketDelayer : public inet::queueing::PacketDelayer {
   protected:
    virtual void handleMessage(cMessage *message) override;

   public:
    virtual void pushPacket(Packet *packet, cGate *gate) override;
};

}  // namespace packetprocessing
}  // namespace satellite
}  // namespace flora

#endif // __FLORA_SATELLITE_PACKETPROCESSING_TAGBASEDPACKETDELAYER_H_
