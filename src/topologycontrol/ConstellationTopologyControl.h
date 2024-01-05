/*
 * ConstellationTopologyControl.h
 *
 * Created on: Dec 20, 2022
 *     Author: Robin Ohs
 */

#ifndef __FLORA_TOPOLOGYCONTROL_CONSTELLATIONTOPOLOGYCONTROL_H_
#define __FLORA_TOPOLOGYCONTROL_CONSTELLATIONTOPOLOGYCONTROL_H_

#include "TopologyControlBase.h"
#include "routing/core/DijkstraShortestPath.h"
#include "core/Timer.h"
#include "routing/RoutingBase.h"
#include "routing/RoutingBaseGs.h"

using namespace omnetpp;
using namespace flora::satellite;
using namespace flora::core;

namespace flora {

namespace topologycontrol {

class ConstellationTopologyControl : public TopologyControlBase {
   public:
    bool isStillConnectedAt(int gsId, int satId, simtime_t offset) override;
    const std::vector<std::vector<int>> &getCostMatrix() {
        return costMatrix;
    }

   protected:
    ~ConstellationTopologyControl();
    virtual void initialize(int stage) override;
    void handleMessage(cMessage *msg) override;
    virtual void initTopology() override;
    virtual void updateTopology() override;
    virtual void trackTopologyChange() override;

    std::vector<routing::RoutingBase *> satRoutingBases;
    std::vector<routing::RoutingBaseGs *> gsRoutingBases;
    std::vector<std::vector<int>> costMatrix;

    double timeSliceInterval = -1;
    ClockEvent *timeSliceTimer = nullptr;
    simtime_t lastChange = 0;

    bool topologyChangeByTimeSliceTimer = false;

   private:
    void updateIntraSatelliteLinks();
    void updateInterSatelliteLinks();
    void updateGroundstationLinks();
    void updateISLInWalkerDelta();
    void updateISLInWalkerStar();
};

}  // namespace topologycontrol
}  // namespace flora

#endif  // __FLORA_TOPOLOGYCONTROL_CONSTELLATIONTOPOLOGYCONTROL_H_
