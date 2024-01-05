/*
 * ForwardingTable.cc
 *
 *  Created on: Jun 01, 2023
 *      Author: Robin Ohs
 */

#include "ForwardingTable.h"

namespace flora {

ForwardingTable::ForwardingTable() {
}

ForwardingTable::~ForwardingTable() {
}

void ForwardingTable::printForwardingTable() const {
#ifndef NDEBUG
    EV_DEBUG << "-- Forwarding table --\n";
    EV_DEBUG << ::inet::utils::stringf("%-10s %-10s\n",
                                       "Destination", "Out");

    for (auto const& x : routes) {
        auto dst = x.first;
        auto out = to_string(x.second);
        EV_DEBUG << ::inet::utils::stringf("%-10d %-10s\n", dst, out.c_str());
    }
    EV_DEBUG << "\n";
#endif
}

void ForwardingTable::setRoute(int satId, isldirection::ISLDirection dir) {
    routes.emplace(satId, dir);
}

void ForwardingTable::removeRoute(int satId) {
    routes.erase(satId);
}

void ForwardingTable::clearRoutes() {
    routes.clear();
}

isldirection::ISLDirection ForwardingTable::getNextHop(int satId) {
    try {
        return routes.at(satId);
    } catch (const std::out_of_range& oore) {
        throw routing::core::NoSuchRouteException(satId);
    }
}

}  // namespace flora