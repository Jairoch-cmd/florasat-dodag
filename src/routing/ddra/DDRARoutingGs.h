/*
 * DDRARoutingGs.h
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DDRAROUTINGGS_H_
#define __FLORA_ROUTING_DDRAROUTINGGS_H_

#include "DDRARoutingHeader_m.h"
#include "FailedLink.h"
#include "core/utils/SetUtils.h"
#include "inet/common/clock/ClockUserModuleMixin.h"
#include "routing/RoutingBaseGs.h"

namespace flora {
namespace routing {
namespace ddra {

class DDRARoutingGs : public ClockUserModuleMixin<RoutingBaseGs> {
   protected:
    double timeSliceInterval = -1;
    ClockEvent *timeSliceTimer = nullptr;

    std::set<int> congestedSats;
    std::vector<FailedLink> failedLinks;

   public:
    virtual std::pair<int, int> calculateFirstAndLastSatellite(int dstGs) override;
    virtual void handlePacket(inet::Packet *pkt) override;
    virtual void handleTopologyChange() override;

   protected:
    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;
    void applyDynamicRoutes();
};

}  // namespace ddra
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DDRAROUTINGGS_H_
