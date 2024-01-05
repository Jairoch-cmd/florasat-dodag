/*
 * GroundForwardingTable.h
 *
 *  Created on: Aug 30, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_GROUNDFORWARDINGTABLE_H_
#define __FLORA_ROUTING_GROUNDFORWARDINGTABLE_H_

#include <omnetpp.h>

#include <unordered_map>

#include "core/ISLDirection.h"
#include "inet/common/INETDefs.h"
#include "inet/common/INETUtils.h"
#include "inet/common/ModuleAccess.h"
#include "routing/core/NoSuchRouteException.h"

using namespace omnetpp;
using namespace inet;
using namespace flora::core;

namespace flora {

class GroundForwardingTable {
   public:
    GroundForwardingTable();
    ~GroundForwardingTable();

    /** @brief Prints the forwarding table for debugging purposes. */
    void printForwardingTable() const;

    void setRoute(int gsId, int firstSat, int lastSat);
    void removeRoute(int gsId);
    void clearRoutes();

    /**
     * @brief Gets the first and last sat for gsId.
     *
     * @throws NoSuchRouteException: if there is no route to the given gsId.
     */
    std::pair<int, int> getHop(int gsId);

   private:
    std::unordered_map<int, std::pair<int, int>> routes;
};

}  // namespace flora

#endif  // __FLORA_ROUTING_GROUNDFORWARDINGTABLE_H_
