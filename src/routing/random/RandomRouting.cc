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

void RandomRouting::preparePacket(inet::Packet* pkt) {
    Enter_Method("preparePacket");
    auto cstHeader = pkt->peekAtFront<CstRoutingHeader>();
    auto rrHeader = makeShared<RandomRoutingHeader>();
    rrHeader->setChunkLength(B(8));
    rrHeader->setDstGs(cstHeader->getDstGs());
    rrHeader->setTTL(maxHops);
    pkt->insertAtFront(rrHeader);
}

void RandomRouting::wrapUpPacket(inet::Packet* pkt) {
    Enter_Method("wrapUpPacket");
    auto header = pkt->removeAtFront<RandomRoutingHeader>();
    // TODO: Record remaining hops
}

void RandomRouting::handlePacket(satellite::PacketSender* sender, inet::Packet* pkt) {
    Enter_Method("handlePacket");

    auto header = pkt->removeAtFront<RandomRoutingHeader>();
    int dstGs = header->getDstGs();

    int ttl = header->getTTL() - 1;
    header->setTTL(ttl);
    pkt->insertAtFront(header);

    // check if connected to destination groundstation
    if (getGroundlinkIndex(sat->getIndex(), dstGs) != -1) {
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
        return;
    }

    // if ttl has reached 0 and no groundlink is reached
    if (ttl <= 0) {
        sender->dropPacket(pkt, PacketDropReason::HOP_LIMIT_REACHED, false);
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