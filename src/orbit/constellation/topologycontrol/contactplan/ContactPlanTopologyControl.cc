/*
 * TopologyControl.cc
 *
 * Created on: Dec 20, 2022
 *     Author: Robin Ohs
 */

#include "ContactPlanTopologyControl.h"

#include <cmath>

namespace florasat {

Define_Module(ContactPlanTopologyControl);

void ContactPlanTopologyControl::initialize(int stage) {
    TopologyControlBase::initialize(stage);
    if (stage == inet::INITSTAGE_LOCAL) {
        maxRangeIsl = par("maxRangeIsl");
        maxRangeGs = par("maxRangeGs");
        contactPlan = check_and_cast<ContactPlan *>(getSystemModule()->getSubmodule("contactPlan"));
        ASSERT(contactPlan != nullptr);
    }
}

void ContactPlanTopologyControl::update_intra_plane_isls(RoutingTopology &topo, bool connect_modules) const {
    EV << "updateInterSatelliteLinks: starting" << endl;

    int numSatellites = m_satellites.size();
    int numGroundStations = m_groundstations.size();

    // TODO: This method was unimplemented?
}

void ContactPlanTopologyControl::update_inter_plane_isls(RoutingTopology &topo, bool connect_modules) const {
    EV << "updateInterSatelliteLinks: starting" << endl;

    int numSatellites = m_satellites.size();

    for (size_t sat1Id = 0; sat1Id < numSatellites; sat1Id++) {
        Satellite *sat1 = m_satellites.at(sat1Id);
        for (size_t sat2Id = 0; sat2Id < numSatellites; sat2Id++) {
            Satellite *sat2 = m_satellites.at(sat2Id);
            int shiftedSat1 = getShiftedSatelliteId(sat1Id);
            int shiftedSat2 = getShiftedSatelliteId(sat2Id);
            if (isIslContactValid(sat1, sat2) && (contactStarts.count(std::pair<int, int>(shiftedSat1, shiftedSat2)) == 0 || contactStarts.count(std::pair<int, int>(shiftedSat2, shiftedSat1)) == 0)) {
                EV << "Starting Contact: " << endl;
                contactStarts.emplace(std::pair<int, int>(shiftedSat1, shiftedSat2), simTime().dbl());
            } else if (!isIslContactValid(sat1, sat2) && contactStarts.count(std::pair<int, int>(shiftedSat1, shiftedSat2)) > 0 && contactStarts.count(std::pair<int, int>(shiftedSat2, shiftedSat1)) > 0) {
                EV << "Ending Contact: " << endl;
                double startTime = contactStarts.at(std::pair<int, int>(shiftedSat1, shiftedSat2));
                double endTime = simTime().dbl();
                contactPlan->addContact(startTime, endTime, shiftedSat1 + 1, shiftedSat2 + 1, 1000, 1);
                contactPlan->addContact(startTime, endTime, shiftedSat2 + 1, shiftedSat1 + 1, 1000, 1);
                contactPlan->addRange(startTime, endTime, shiftedSat1 + 1, shiftedSat2 + 1, 0, 1);
                contactStarts.erase(std::pair<int, int>(shiftedSat1, shiftedSat2));
            }
        }
    }
    contactPlan->updateContactRanges();
    contactPlan->sortContactIdsBySrcByStartTime();
    contactPlan->printContactPlan();
}

/**
 * Updates the links between each Groundstation and Satellites based on a ContactPlan instance.
 */
void ContactPlanTopologyControl::update_groundstation_links(RoutingTopology &topo, bool connect_modules) const {
    EV << "updateGroundstationLinks: starting" << endl;

    int numSatellites = m_satellites.size();
    int numGroundStations = m_groundstations.size();

    for (size_t gsId = 0; gsId < numGroundStations; gsId++) {
        GroundStation *gs = m_groundstations.at(gsId);
        for (size_t satId = 0; satId < numSatellites; satId++) {
            Satellite *sat = m_satellites.at(satId);
            if (isGroundStationContactValid(gs, sat) && contactStarts.count(std::pair<int, int>(gsId, getShiftedSatelliteId(satId))) == 0) {
                EV << "Starting Contact: " << endl;
                contactStarts.emplace(std::pair<int, int>(gsId, getShiftedSatelliteId(satId)), simTime().dbl());
            } else if (!isGroundStationContactValid(gs, sat) && contactStarts.count(std::pair<int, int>(gsId, getShiftedSatelliteId(satId))) > 0) {
                EV << "Ending Contact: " << endl;
                double startTime = contactStarts.at(std::pair<int, int>(gsId, getShiftedSatelliteId(satId)));
                double endTime = simTime().dbl();
                contactPlan->addContact(startTime, endTime, gsId + 1, getShiftedSatelliteId(satId) + 1, 1000, 1);
                contactPlan->addContact(startTime, endTime, getShiftedSatelliteId(satId) + 1, gsId + 1, 1000, 1);
                contactPlan->addRange(startTime, endTime, gsId + 1, getShiftedSatelliteId(satId) + 1, 0, 1);
                contactStarts.erase(std::pair<int, int>(gsId, getShiftedSatelliteId(satId)));
            }
        }
    }
    contactPlan->updateContactRanges();
    contactPlan->sortContactIdsBySrcByStartTime();
    contactPlan->printContactPlan();
}

bool ContactPlanTopologyControl::isGroundStationContactValid(GroundStation *gs, Satellite *sat) const {
    double distance = sat->getDistance(gs);
    EV << "Distance: " << distance << " (KM)"
       << " GS: " << gs->getId() + 1 << " Sat: " << getShiftedSatelliteId(sat->getId()) + 1 << endl;
    return distance < maxRangeGs;
}

bool ContactPlanTopologyControl::isIslContactValid(Satellite *sat1, Satellite *sat2) const {
    double distance = sat1->getDistance(sat2);
    EV << "Distance: " << distance << " (KM)"
       << " Sat 1: " << getShiftedSatelliteId(sat1->getId()) + 1 << " Sat 2: " << getShiftedSatelliteId(sat2->getId()) + 1 << endl;
    return distance < maxRangeIsl;
}

int ContactPlanTopologyControl::getShiftedSatelliteId(int satId) const {
    int numGroundStations = m_groundstations.size();
    return numGroundStations + satId + 1;
}

}  // namespace florasat
