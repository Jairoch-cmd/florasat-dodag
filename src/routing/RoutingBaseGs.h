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

#include "ground/GroundStationRoutingBase.h"
#include "routing/GroundForwardingTable.h"
#include "routing/core/DijkstraShortestPath.h"
#include "routing/core/NoSuchRouteException.h"
#include "topologycontrol/TopologyControlBase.h"

namespace flora {
namespace routing {

using namespace omnetpp;
using namespace inet;
using namespace isldirection;

class RoutingBaseGs : public cSimpleModule, public GroundForwardingTable {
   protected:
    topologycontrol::TopologyControlBase *topologyControl = nullptr;
    GroundStationRoutingBase *gs = nullptr;
    int gsId = -1;

   public:
    virtual std::pair<int, int> calculateFirstAndLastSatellite(int dstGs);

    /**
     * Called if a normal packet arrives from a satellite.
     * Can be used to remove headers.
     */
    virtual void receivePacket(inet::Packet *pkt){};

    /**
     * Called before a normal packet is send by satellite.
     * Can be used to add headers.
     */
    virtual void prepareSendPacket(inet::Packet *pkt, int firstSat, int lastSat, int dstGs){};

    /**
     * Called if a control packet arrives from a satellite.
     * Can be used for congestion control and similar.
     */
    virtual void handlePacket(inet::Packet *pkt){};

    /**
     * Handler that is called on all pre-plannable topology changes.
     * E.g., is not called if ISL connection does no longer work.
     * Can be used to simulate preplanned data.
     *
     * @param topologyChanges indicates whether a time slice has ended or actual changes to topology occurred.
     *
     */
    virtual void handleTopologyChange(bool topologyChanges);

   protected:
    int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void initialize(int stage) override;

    /**
     * Handler for omnetpp self messages.
     */
    virtual void handleMessage(cMessage *msg) override {
        error("Unsupported");
    }

   private:
    void recalculateRoutes();
};

}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_ROUTINGBASEGS_H_
