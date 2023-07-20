/*
 * RandomRouting.cc
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#include "RandomRouting.h"

namespace flora {
namespace routing {

Define_Module(RandomRouting);

void RandomRouting::handlePacket(inet::Packet* pkt) {
    Enter_Method("handlePacket");

    auto tag = pkt->getTag<routing::CstRoutingTag>();
    int dstGs = tag->getDstGs();

    // check if connected to destination groundstation
    if (getGroundlinkIndex(sat->getIndex(), dstGs) != -1) {
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
        return;
    }

    ISLDirection dir;
    int rounds = 0;
    // if not connected to destination find random
    while (true) {
        int gate = intrand(4);
        if (gate == 0) {
            if (sat->hasLeftSat()) {
                dir = ISLDirection::LEFT;
                break;
            }
        } else if (gate == 1) {
            if (sat->hasUpSat()) {
                dir = ISLDirection::UP;
                break;
            }
        } else if (gate == 2) {
            if (sat->hasRightSat()) {
                dir = ISLDirection::RIGHT;
                break;
            }
        } else if (gate == 3) {
            if (sat->hasDownSat()) {
                dir = ISLDirection::DOWN;
                break;
            }
        }
        rounds++;
        // if no direction was found in 5 rounds, drop packet
        if (rounds == 5) {
            sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, false);
            return;
        }
    }

    sender->sendMessage(pkt, dir, false, -1);
}

}  // namespace routing
}  // namespace flora