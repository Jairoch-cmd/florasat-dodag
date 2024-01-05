/*
 * DiscoRoutingGs.h
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DISCOROUTINGGS_H_
#define __FLORA_ROUTING_DISCOROUTINGGS_H_

#include "routing/RoutingBaseGs.h"
#include "routing/core/NoSuchRouteException.h"
#include "routing/core/MinHopCount.h"
#include <set>

namespace flora {
namespace routing {
namespace disco {

class DiscoRoutingGs : public RoutingBaseGs {
   public:
    virtual std::pair<int, int> calculateFirstAndLastSatellite(int dstGs) override;
};

}  // namespace disco
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DISCOROUTINGGS_H_
