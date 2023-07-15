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
    virtual void sendMessage(inet::Packet *pkt) = 0;
};

}  // namespace satellite
}  // namespace flora

#endif  // __FLORA_SATELLITE_PACKETSENDER_H_
