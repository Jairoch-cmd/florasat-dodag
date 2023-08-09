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
    if (getGroundlinkIndex(satId, dstGs) != -1) {
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, dstGs);
        return;
    }

    std::vector<ISLDirection> availableDirections;

    // pre-plannable data
    if (sat->hasLeftSat()) {
        availableDirections.emplace_back(ISLDirection::LEFT);
    }
    if (sat->hasUpSat()) {
        availableDirections.emplace_back(ISLDirection::UP);
    }
    if (sat->hasRightSat()) {
        availableDirections.emplace_back(ISLDirection::RIGHT);
    }
    if (sat->hasDownSat()) {
        availableDirections.emplace_back(ISLDirection::DOWN);
    }

    if (availableDirections.empty()) {
        sender->dropPacket(pkt, PacketDropReason::NO_ROUTE_FOUND, true);
    } else {
        int index = intrand(availableDirections.size());
        ISLDirection dir = availableDirections[index];
        sender->sendMessage(pkt, dir, false, -1);
    }
}

}  // namespace routing
}  // namespace flora