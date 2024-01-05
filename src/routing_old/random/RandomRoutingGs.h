/*
 * RandomRoutingGs.h
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_RANDOMROUTINGGS_H_
#define __FLORA_ROUTING_RANDOMROUTINGGS_H_

#include "routing/RoutingBaseGs.h"

namespace flora {
namespace routing {
namespace random {

class RandomRoutingGs : public RoutingBaseGs {
   public:
    virtual std::pair<int, int> calculateFirstAndLastSatellite(int dstGs) override;
};

}  // namespace random
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_RANDOMROUTINGGS_H_
