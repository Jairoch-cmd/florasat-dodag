/*
 * RoutingBaseGs.h
 *
 * Created on: Jul 21, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_ROUTINGBASEGS_H_
#define __FLORA_ROUTING_ROUTINGBASEGS_H_

#include <omnetpp.h>

#include <vector>

#include "routing/core/DijkstraShortestPath.h"
#include "topologycontrol/TopologyControlBase.h"
#include "ground/GroundStationRoutingBase.h"

namespace flora {
namespace routing {

using namespace omnetpp;
using namespace inet;
using namespace isldirection;

class RoutingBaseGs : public cSimpleModule {
   protected:
    topologycontrol::TopologyControlBase *topologyControl = nullptr;
    GroundStationRoutingBase *gs = nullptr;

    int gsId = -1;

   public:
    virtual std::pair<int, int> calculateFirstAndLastSatellite(int dstGs);

    /**
     * Called if a control packet arrives from a satellite.
     * Can be used for congestion control and similar.
     */
    virtual void handlePacket(inet::Packet *pkt){};

   protected:
    int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void initialize(int stage) override;

    /**
     * Handler for omnetpp self messages.
     */
    virtual void handleMessage(cMessage *msg) override {
        error("Unsupported");
    }
};

}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_ROUTINGBASEGS_H_
