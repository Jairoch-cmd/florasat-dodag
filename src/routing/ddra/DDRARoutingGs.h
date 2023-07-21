/*
 * DDRARoutingGs.h
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DDRAROUTINGGS_H_
#define __FLORA_ROUTING_DDRAROUTINGGS_H_

#include "inet/common/clock/ClockUserModuleMixin.h"
#include "routing/RoutingBaseGs.h"
#include "DDRARoutingHeader_m.h"
#include "core/utils/SetUtils.h"
#include "routing/core/NoSuchRouteException.h"

namespace flora {
namespace routing {
namespace ddra {

class DDRARoutingGs : public ClockUserModuleMixin<RoutingBaseGs> {
   protected:
    double timeSliceInterval = -1;
    ClockEvent *timeSliceTimer = nullptr;

    std::set<int> congestedSats;
    std::unordered_map<int, std::set<int>> failedLinks;

   public:
    virtual std::pair<int, int> calculateFirstAndLastSatellite(int dstGs) override;
    virtual void handlePacket(inet::Packet *pkt) override;

   protected:
    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;
};

}  // namespace ddra
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DDRAROUTINGGS_H_
