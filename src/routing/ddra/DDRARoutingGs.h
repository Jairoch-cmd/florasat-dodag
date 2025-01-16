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
#include "routing/RoutingBaseGs.h"
#include "routing/GroundForwardingTable.h"
#include "topologycontrol/ConstellationTopologyControl.h"


namespace flora {
namespace routing {
namespace ddra {

class DDRARoutingGs : public RoutingBaseGs {
   protected:
    std::vector<std::vector<int>> costMatrix;
    std::set<int> congestedSats;
    std::vector<FailedLink> failedLinks;
    std::set<int> knownUnroutableGs;

   public:
    virtual std::pair<int, int> calculateFirstAndLastSatellite(int dstGs) override;
    virtual void handlePacket(inet::Packet *pkt) override;
    virtual void prepareSendPacket(inet::Packet *pkt, int firstSat, int lastSat, int dstGs) override;
    virtual void receivePacket(inet::Packet *pkt) override;
    virtual void handleTopologyChange(bool topologyChanges) override;

   protected:
    virtual void initialize(int stage) override;
    void recalculateRoutes();
};

}  // namespace ddra
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DDRAROUTINGGS_H_
