/*
 * PacketSender.h
 *
 *  Created on: Jul 15, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_SATELLITE_PACKETSENDER_H_
#define __FLORA_SATELLITE_PACKETSENDER_H_

#include "inet/common/packet/Packet.h"

namespace flora {
namespace satellite {

class PacketSender {
   public:
    virtual void sendMessage(Packet *sendPkt, isldirection::ISLDirection dir, bool silent, int dstGs = -1) = 0;

    virtual void dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) = 0;
};

}  // namespace satellite
}  // namespace flora

#endif  // __FLORA_SATELLITE_PACKETSENDER_H_
