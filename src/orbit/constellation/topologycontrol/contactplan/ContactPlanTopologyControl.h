/*
 * DtnTopologyControl.h
 *
 * Created on: Jun 16, 2023
 *     Author: Sebastian Montoya
 */

#pragma once

#include "orbit/constellation/topologycontrol/TopologyControlBase.h"
#include "routing_old/dtn/contactplan/ContactPlan.h"

namespace florasat {

class ContactPlanTopologyControl : public TopologyControlBase {
   public:
   protected:
    virtual void initialize(int stage) override;

    virtual void update_intra_plane_isls(RoutingTopology &topo, bool connect_modules) const override;
    virtual void update_inter_plane_isls(RoutingTopology &topo, bool connect_modules) const override;
    virtual void update_groundstation_links(RoutingTopology &topo, bool connect_modules) const override;

    int getShiftedSatelliteId(int satId) const;
    bool isGroundStationContactValid(GroundStation *gs, Satellite *sat) const;
    bool isIslContactValid(Satellite *sat1, Satellite *sat2) const;

   protected:
    int maxRangeIsl;
    int maxRangeGs;
    ContactPlan *contactPlan;
    /** @brief Structs that represent connections between nodes, groundstations or satellites */
    mutable std::map<std::pair<int, int>, double> contactStarts;
};

}  // namespace florasat
