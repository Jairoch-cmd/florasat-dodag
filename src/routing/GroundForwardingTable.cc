/*
 * ForwardingTable.cc
 *
 *  Created on: Jun 01, 2023
 *      Author: Robin Ohs
 */

#include "GroundForwardingTable.h"

namespace flora {

GroundForwardingTable::GroundForwardingTable() {
}

GroundForwardingTable::~GroundForwardingTable() {
}

void GroundForwardingTable::printForwardingTable() const {
#ifndef NDEBUG
    EV_DEBUG << "-- Forwarding table --\n";
    EV_DEBUG << ::inet::utils::stringf("%-10s %-10s %-10s\n",
                                       "Destination", "FirstSat", "LastSat");

    for (auto const& x : routes) {
        auto dst = x.first;
        auto out1 = x.second.first;
        auto out2 = x.second.second;
        EV_DEBUG << ::inet::utils::stringf("%-10d %-10d %-10d\n", dst, out1, out2);
    }
    EV_DEBUG << "\n";
#endif
}

void GroundForwardingTable::setRoute(int gsId, int firstSat, int lastSat) {
    routes.emplace(gsId, std::make_pair(firstSat, lastSat));
}

void GroundForwardingTable::removeRoute(int gsId) {
    routes.erase(gsId);
}

void GroundForwardingTable::clearRoutes() {
    routes.clear();
}

std::pair<int, int> GroundForwardingTable::getHop(int gsId) {
    try {
        return routes.at(gsId);
    } catch (const std::out_of_range& oore) {
        throw routing::core::NoSuchRouteException(gsId);
    }
}

}  // namespace flora