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

ISLDirection RandomRouting::routePacket(inet::Ptr<const flora::RoutingHeader> rh) {
    Enter_Method("routePacket");
    int dstGs = rh->getDstGs();

    // check if connected to destination groundstation
    int groundlinkIndex = RoutingBase::getGroundlinkIndex(sat->getIndex(), dstGs);
    if (groundlinkIndex != -1) {
        return ISLDirection::GROUNDLINK;
    }

    // if not connected to destination find random
    while (true) {
        int gate = intrand(4);
        if (gate == 0 && sat->hasLeftSat()) {
            return ISLDirection::LEFT;
        } else if (gate == 1 && sat->hasUpSat()) {
            return ISLDirection::UP;
        } else if (gate == 2 && sat->hasRightSat()) {
            return ISLDirection::RIGHT;
        } else if (gate == 3 && sat->hasDownSat()) {
            return ISLDirection::DOWN;
        } else {
            error("No route found.");
        }
    }
}

}  // namespace routing
}  // namespace flora