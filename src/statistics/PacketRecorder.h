/*
 * PacketRecorder.h
 *
 * Created on: Aug 07, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_STATISTICS_PACKETRECORDER_H_
#define __FLORA_STATISTICS_PACKETRECORDER_H_

#include <omnetpp.h>
#include <fstream>
#include <string>

#include "inet/common/INETUtils.h"
#include "inet/common/Simsignals.h"
#include "inet/common/TimeTag.h"
#include "inet/common/packet/Packet.h"
#include "routing/CstRoutingTag_m.h"

using namespace omnetpp;
using namespace inet;

namespace flora {
namespace statistics {

struct PacketRepr {
    routing::CstPacketType type;
    inet::PacketDropReason reason;
    int64_t size;
    int srcSat;
    int dstSat;
    int srcGs;
    int dstGs;
    int hops;
    int64_t created;
    int64_t recorded;
    int64_t queueDelay;
    int64_t procDelay;
    int64_t transDelay;
    int64_t propDelay;
};

class PacketRecorder : public cSimpleModule {
   public:
    PacketRecorder();

    void recordPacket(inet::Packet *packet, PacketDropReason reason = PacketDropReason::OTHER_PACKET_DROP);

   protected:
    virtual ~PacketRecorder();

    virtual void initialize() override;
    virtual void finish() override;
    virtual void handleMessage(cMessage *msg) override;

    void writeCsv();

   protected:
    std::vector<PacketRepr> packets;
    int numPackets = 0;
    std::string filename;
};

}  // namespace statistics
}  // namespace flora

#endif  // __FLORA_STATISTICS_PACKETRECORDER_H_
