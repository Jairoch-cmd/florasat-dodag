/*
 * ConstellationTopologyControl.h
 *
 *  Created on: Oct 21, 2025
 *      Author: root
 *
 *  Extended for the Ground-Station-oriented DODAG routing algorithm.
 *
 *  ConstellationTopologyControl maintains one global DODAG for each
 *  Ground Station. Satellites will later consult these global tables
 *  instead of calculating their own routes independently.
 */

#ifndef GLOBAL_TOPOLOGY_CONTROL_CONSTELLATIONTOPOLOGYCONTROL_H_
#define GLOBAL_TOPOLOGY_CONTROL_CONSTELLATIONTOPOLOGYCONTROL_H_

#include <climits>
#include <vector>

#include "TopologyControlBase.h"

#include "Global/Utilities/Timer.h"
#include "Global/Utilities/Routing_Core/DijkstraShortestPath.h"

#include "Nodes/_10_Terminal/Ter.h"

#include "Global/Base/_30_Network/Base_Routing.h"
#include "Global/Base/_30_Network/Ter_Base_Routing.h"

using namespace routing;

namespace topologycontrol {

class ConstellationTopologyControl : public TopologyControlBase {

public:
    /*
     * Determine whether a satellite-ground connection will remain
     * available after the specified simulation-time offset.
     */
    bool isStillConnectedAt(
        int gsId,
        int satId,
        simtime_t offset,
        bool isGS = true
    ) override;

    /*
     * Return the current satellite-to-satellite cost matrix.
     */
    const std::vector<std::vector<int>>& getCostMatrix() const {
        EV << "getCostMatrix" << endl;
        return costMatrix;
    }

    /*
     * Return the complete global DODAG parent table.
     *
     * dodagParentByGs[gsId][satId] contains the next satellite
     * that satId must use to move toward Ground Station gsId.
     *
     * A value of -1 means either:
     *
     *  - the satellite is directly connected to the GS; or
     *  - the GS is not reachable from that satellite.
     *
     * The corresponding rank must be checked to distinguish both cases.
     */
    const std::vector<std::vector<int>>&
    getDodagParentByGs() const {
        return dodagParentByGs;
    }

    /*
     * Return the complete global DODAG rank table.
     *
     * dodagRankByGs[gsId][satId] contains the total path cost from
     * satId to gsId, including the final satellite-to-GS link.
     *
     * INT_MAX means that the GS is currently unreachable.
     */
    const std::vector<std::vector<int>>&
    getDodagRankByGs() const {
        return dodagRankByGs;
    }

    /*
     * Return the parent of one satellite in the DODAG associated
     * with a specific Ground Station.
     */
    int getDodagParent(
        int gsId,
        int satId
    ) const;

    /*
     * Return the rank/cost of one satellite in the DODAG associated
     * with a specific Ground Station.
     */
    int getDodagRank(
        int gsId,
        int satId
    ) const;

protected:
    virtual ~ConstellationTopologyControl();

    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;

    virtual void initTopology() override;
    virtual void updateTopology() override;
    virtual void trackTopologyChange() override;

    /*
     * Time-slice configuration used to notify routing protocols
     * periodically, even when no physical link has changed.
     */
    double timeSliceInterval = -1;
    ClockEvent *timeSliceTimer = nullptr;

    simtime_t lastChange = 0;

    bool topologyChangeByTimeSliceTimer = false;

    /*
     * Current ISL cost matrix.
     *
     * costMatrix[srcSat][dstSat] contains the cost of the direct
     * satellite link, or the value used by the shortest-path
     * implementation to represent a missing link.
     */
    std::vector<std::vector<int>> costMatrix;

    /*
     * Global Ground-Station-oriented DODAG tables.
     *
     * There is one row for every Ground Station and one column
     * for every satellite.
     *
     * dodagParentByGs[gsId][satId]:
     *     Next satellite toward Ground Station gsId.
     *
     * dodagRankByGs[gsId][satId]:
     *     Total cost from satId to Ground Station gsId,
     *     including the final ground link.
     */
    std::vector<std::vector<int>> dodagParentByGs;
    std::vector<std::vector<int>> dodagRankByGs;

    /*
     * References to the routing modules that must be notified when
     * the topology changes.
     */
    std::vector<routing::Base_Routing *> satRoutingBases;

    std::vector<routing::Ter_Base_Routing *>
        devicesRoutingBases;

    std::vector<routing::Ter_Base_Routing *>
        gsRoutingBases;

    bool dodagVisualizationEnabled = true;


private:
    /*
     * Update physical and logical connections.
     */
    void updateIntraSatelliteLinks();
    void updateInterSatelliteLinks();
    void updateGroundstationLinks();
    void updateLoraDevices();

    void updateISLInWalkerDelta();
    void updateISLInWalkerStar();

    /*
     * Rebuild every Ground-Station-oriented DODAG after a topology
     * or cost-matrix change.
     */
    void rebuildGroundStationDodags();

    /*
     * Build the complete DODAG associated with one Ground Station.
     *
     * The resulting parent and rank values are stored for every
     * satellite in dodagParentByGs and dodagRankByGs.
     */
    void buildDodagForGroundStation(int gsId);

    /*
     * Visualización del DODAG en Qtenv.
     */
    void resetDodagVisualization();
    void visualizeDodag(
        int gsId,
        const char *color,
        const char *style
    );

    bool colorSatelliteLink(
        int satelliteId,
        int parentSatelliteId,
        const char *color,
        int width = 1,
        const char *style = "solid"
    );

    bool findDirectionToNeighbor(
        Sat *satellite,
        int neighborId,
        isldirection::ISLDirection& direction
    ) const;

    bool colorGroundStationLink(
        int gsId,
        int satelliteId,
        const char *color,
        int width = 2,
        const char *style = "solid"
    );
};

} // namespace topologycontrol

#endif /* GLOBAL_TOPOLOGY_CONTROL_CONSTELLATIONTOPOLOGYCONTROL_H_ */
