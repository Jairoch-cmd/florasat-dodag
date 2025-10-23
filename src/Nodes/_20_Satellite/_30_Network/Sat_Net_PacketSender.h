/*
 * Sat_Net_PacketSender.h
 *
 *  Created on: Oct 20, 2025
 *      Author: root
 */

#ifndef NODES__20_SATELLITE__30_NETWORK_SAT_NET_PACKETSENDER_H_
#define NODES__20_SATELLITE__30_NETWORK_SAT_NET_PACKETSENDER_H_


#include "Global/Utilities/ISLDirection_m.h"
#include "inet/common/Simsignals_m.h"
#include "inet/common/packet/Packet.h"

using namespace core::isldirection;
using namespace inet;

namespace satellite {

class Sat_Net_PacketSender {
   public:
    virtual void sendMessage(Packet *sendPkt, ISLDirection dir, bool silent, int dstGs = -1) = 0;

    virtual void dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) = 0;
};

}  // namespace satellite




#endif /* NODES__20_SATELLITE__30_NETWORK_SAT_NET_PACKETSENDER_H_ */
