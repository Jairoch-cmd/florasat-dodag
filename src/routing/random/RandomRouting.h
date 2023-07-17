/*
 * RandomRouting.h
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_RANDOMROUTING_H_
#define __FLORA_ROUTING_RANDOMROUTING_H_

#include <omnetpp.h>

#include "RandomRoutingHeader_m.h"
#include "core/Utils.h"
#include "inet/common/packet/Packet.h"
#include "routing/RoutingBase.h"

namespace flora {
namespace routing {

class RandomRouting : public RoutingBase {
   public:
    void preparePacket(inet::Packet* pkt) override;
    void wrapUpPacket(inet::Packet* pkt) override;
    void handlePacket(satellite::PacketSender* sender, inet::Packet* pkt) override;
};

}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_RANDOMROUTING_H_
