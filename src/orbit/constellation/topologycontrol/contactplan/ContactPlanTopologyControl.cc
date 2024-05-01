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

<<<<<<< HEAD:src/topologycontrol/ContactPlanTopologyControl.cc
void ContactPlanTopologyControl::finish(){
    endOfSim = true;
    if (!interPlaneIslDisabled)
        updateInterSatelliteLinks();
    contactPlan->writeContactPlan();
}

void ContactPlanTopologyControl::updateTopology() {
    core::Timer timer = core::Timer();
    // update ISL links and groundlinks
    topologyChanged = false;
    /*if (!interPlaneIslDisabled){
        updateInterSatelliteLinks();
    }*/
    updateInterSatelliteLinks();
    updateGroundstationLinks();
=======
void ContactPlanTopologyControl::update_intra_plane_isls(RoutingTopology &topo, bool connect_modules) const {
    EV << "updateInterSatelliteLinks: starting" << endl;
>>>>>>> master:src/orbit/constellation/topologycontrol/contactplan/ContactPlanTopologyControl.cc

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
                if (simTime().dbl() != 0.0) {
                    contactStarts.emplace(std::pair<int, int>(gsId, getShiftedSatelliteId(satId)), simTime().dbl());
                }
            } else if (!isGroundStationContactValid(gs, sat) && contactStarts.count(std::pair<int, int>(gsId, getShiftedSatelliteId(satId))) > 0) {
                EV << "Ending Contact: " << endl;
                double startTime = contactStarts.at(std::pair<int, int>(gsId, getShiftedSatelliteId(satId)));
                double endTime = simTime().dbl();
                contactPlan->addContact(startTime, endTime, gsId + 1, getShiftedSatelliteId(satId), 1000, 1);
                contactPlan->addContact(startTime, endTime, getShiftedSatelliteId(satId), gsId + 1, 1000, 1);
                contactPlan->addRange(startTime, endTime, gsId + 1, getShiftedSatelliteId(satId), 0, 1);
                contactStarts.erase(std::pair<int, int>(gsId, getShiftedSatelliteId(satId)));
            }
        }
    }
    contactPlan->updateContactRanges();
    contactPlan->sortContactIdsBySrcByStartTime();
    contactPlan->printContactPlan();
}

<<<<<<< HEAD:src/topologycontrol/ContactPlanTopologyControl.cc

std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*> ContactPlanTopologyControl::getSamePlaneNeighbors(SatelliteRoutingBase *sat){

    SatelliteRoutingBase* satUp = nullptr;
    SatelliteRoutingBase* satDown = nullptr;
    if (satsPerPlane == 1) return std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*>(satUp, satDown);

    int satId = sat->getId();
    int satNumberinPlane = sat->getNumberInPlane();

    if (satNumberinPlane == 0){
        satUp = satellites.at(satId + 1);
        satDown = satellites.at(satId + satsPerPlane - 1);
    }

    else if (satNumberinPlane == satsPerPlane-1){
        satUp = satellites.at(satId - satsPerPlane + 1);
        satDown = satellites.at(satId - 1);
    }

    else{
        satUp = satellites.at(satId + 1);
        satDown = satellites.at(satId - 1);
    }

    return std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*>(satUp, satDown);
}

std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*> ContactPlanTopologyControl::getAdyadenctPlaneNeighbors(SatelliteRoutingBase *sat){
    SatelliteRoutingBase* satLeft = nullptr;
    SatelliteRoutingBase* satRight = nullptr;
    if (planeCount == 1) return std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*>(satLeft, satRight);

    int satId = sat->getId();
    int satPlane = sat->getPlane();

    if (satPlane == 0){
        satLeft = satellites.at(satId + satsPerPlane * (planeCount-1));
        satRight = satellites.at(satId + satsPerPlane);
    }

    else if (satPlane == planeCount-1){
        satLeft = satellites.at(satId - satsPerPlane);
        satRight = satellites.at(satId - satsPerPlane * (planeCount-1));
    }

    else{
        satLeft = satellites.at(satId - satsPerPlane);
        satRight = satellites.at(satId + satsPerPlane);
    }

    return std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*>(satLeft, satRight);
}

void ContactPlanTopologyControl::updateInterSatelliteLinks() {
    EV << "updateInterSatelliteLinks: starting" << endl;
    if (simTime().dbl() > 0) {
        for (size_t satId = 0; satId < numSatellites; satId++) {
            SatelliteRoutingBase *sat = satellites.at(satId);

            std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*> samePlaneNeighbors = getSamePlaneNeighbors(sat);
            SatelliteRoutingBase* satUp = samePlaneNeighbors.first;
            SatelliteRoutingBase* satDown = samePlaneNeighbors.second;
            std::pair<SatelliteRoutingBase*, SatelliteRoutingBase*> adyadenctPlaneNeighbors = getAdyadenctPlaneNeighbors(sat);
            SatelliteRoutingBase* satLeft = adyadenctPlaneNeighbors.first;
            SatelliteRoutingBase* satRight = adyadenctPlaneNeighbors.second;

            int shiftedSat = getShiftedSatelliteId(sat->getId());
            int shiftedSatDown = -1;
            int shiftedSatUp = -1;
            int shiftedSatRight = -1;
            int shiftedSatLeft = -1;

            if (satDown != nullptr){
               int shiftedSatDown = getShiftedSatelliteId(satDown->getId());
               // Sat Down Connection
               if (isIslContactValid(sat, satDown) && (contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatDown)) == 0 || contactStarts.count(std::pair<int, int>(shiftedSatDown, shiftedSat)) == 0)){
                   connectSatellites(sat, satDown, isldirection::Direction::ISL_DOWN);
                   contactStarts.emplace(std::pair<int, int>(shiftedSat, shiftedSatDown), simTime().dbl());
               } else if ((!isIslContactValid(sat, satDown) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatDown)) > 0) {
                   EV << "Ending Contact Sats: " << endl;
                   double startTime = contactStarts.at(std::pair<int, int>(shiftedSat, shiftedSatDown));
                   double endTime = simTime().dbl();
                   contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatDown, 1000, 1);
                   contactPlan->addContact(startTime, endTime, shiftedSatDown,shiftedSat, 1000, 1);
                   contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatDown, 0, 1);
                   contactStarts.erase(std::pair<int, int>(shiftedSat, shiftedSatDown));
                   disconnectSatellites(sat, satDown, isldirection::Direction::ISL_DOWN);
               } else if ((!isIslContactValid(sat, satDown) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSatDown, shiftedSat)) > 0) {
                   EV << "Ending Contact Sats: " << endl;
                   double startTime = contactStarts.at(std::pair<int, int>(shiftedSatDown, shiftedSat));
                   double endTime = simTime().dbl();
                   contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatDown, 1000, 1);
                   contactPlan->addContact(startTime, endTime, shiftedSatDown,shiftedSat, 1000, 1);
                   contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatDown, 0, 1);
                   contactStarts.erase(std::pair<int, int>(shiftedSatDown, shiftedSat));
                   disconnectSatellites(sat, satDown, isldirection::Direction::ISL_DOWN);
               }
            }
            if (satUp != nullptr){
                int shiftedSatUp = getShiftedSatelliteId(satUp->getId());
                // Sat Up Connection
                if (isIslContactValid(sat, satUp) && (contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatUp)) == 0 || contactStarts.count(std::pair<int, int>(shiftedSatUp, shiftedSat)) == 0)){
                    connectSatellites(sat, satUp, isldirection::Direction::ISL_UP);
                    contactStarts.emplace(std::pair<int, int>(shiftedSat, shiftedSatUp), simTime().dbl());
                } else if ((!isIslContactValid(sat, satUp) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatUp)) > 0) {
                    EV << "Ending Contact Sats: " << endl;
                    double startTime = contactStarts.at(std::pair<int, int>(shiftedSat, shiftedSatUp));
                    double endTime = simTime().dbl();
                    contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatUp, 1000, 1);
                    contactPlan->addContact(startTime, endTime, shiftedSatUp,shiftedSat, 1000, 1);
                    contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatUp, 0, 1);
                    contactStarts.erase(std::pair<int, int>(shiftedSat, shiftedSatUp));
                    disconnectSatellites(sat, satUp, isldirection::Direction::ISL_UP);
                } else if ((!isIslContactValid(sat, satUp) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSatUp, shiftedSat)) > 0) {
                    EV << "Ending Contact Sats: " << endl;
                    double startTime = contactStarts.at(std::pair<int, int>(shiftedSatUp, shiftedSat));
                    double endTime = simTime().dbl();
                    contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatUp, 1000, 1);
                    contactPlan->addContact(startTime, endTime, shiftedSatUp,shiftedSat, 1000, 1);
                    contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatUp, 0, 1);
                    contactStarts.erase(std::pair<int, int>(shiftedSatUp, shiftedSat));
                    disconnectSatellites(sat, satUp, isldirection::Direction::ISL_UP);
                }
            }
            if (satRight != nullptr){
                int shiftedSatRight = getShiftedSatelliteId(satRight->getId());
                // Sat Right Connection
                if (isIslContactValid(sat, satRight) && (contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatRight)) == 0 || contactStarts.count(std::pair<int, int>(shiftedSatRight, shiftedSat)) == 0)){
                    connectSatellites(sat, satRight, isldirection::Direction::ISL_RIGHT);
                    contactStarts.emplace(std::pair<int, int>(shiftedSat, shiftedSatRight), simTime().dbl());
                } else if ((!isIslContactValid(sat, satRight) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatRight)) > 0) {
                    EV << "Ending Contact Sats: " << endl;
                    double startTime = contactStarts.at(std::pair<int, int>(shiftedSat, shiftedSatRight));
                    double endTime = simTime().dbl();
                    contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatRight, 1000, 1);
                    contactPlan->addContact(startTime, endTime, shiftedSatRight,shiftedSat, 1000, 1);
                    contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatRight, 0, 1);
                    contactStarts.erase(std::pair<int, int>(shiftedSat, shiftedSatRight));
                    disconnectSatellites(sat, satRight, isldirection::Direction::ISL_RIGHT);
                } else if ((!isIslContactValid(sat, satRight) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSatRight, shiftedSat)) > 0) {
                    EV << "Ending Contact Sats: " << endl;
                    double startTime = contactStarts.at(std::pair<int, int>(shiftedSatRight, shiftedSat));
                    double endTime = simTime().dbl();
                    contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatRight, 1000, 1);
                    contactPlan->addContact(startTime, endTime, shiftedSatRight,shiftedSat, 1000, 1);
                    contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatRight, 0, 1);
                    contactStarts.erase(std::pair<int, int>(shiftedSatRight, shiftedSat));
                    disconnectSatellites(sat, satRight, isldirection::Direction::ISL_RIGHT);
                }
            }
            if (satLeft != nullptr){
                int shiftedSatLeft = getShiftedSatelliteId(satLeft->getId());
                // Sat Left Connection
                if (isIslContactValid(sat, satLeft) && (contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatLeft)) == 0 || contactStarts.count(std::pair<int, int>(shiftedSatLeft, shiftedSat)) == 0)){
                    connectSatellites(sat, satLeft, isldirection::Direction::ISL_LEFT);
                    contactStarts.emplace(std::pair<int, int>(shiftedSat, shiftedSatLeft), simTime().dbl());
                } else if ((!isIslContactValid(sat, satLeft) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSat, shiftedSatLeft)) > 0) {
                    EV << "Ending Contact Sats: " << endl;
                    double startTime = contactStarts.at(std::pair<int, int>(shiftedSat, shiftedSatLeft));
                    double endTime = simTime().dbl();
                    contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatLeft, 1000, 1);
                    contactPlan->addContact(startTime, endTime, shiftedSatLeft,shiftedSat, 1000, 1);
                    contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatLeft, 0, 1);
                    contactStarts.erase(std::pair<int, int>(shiftedSat, shiftedSatLeft));
                    disconnectSatellites(sat, satLeft, isldirection::Direction::ISL_LEFT);
                } else if ((!isIslContactValid(sat, satLeft) || endOfSim) && contactStarts.count(std::pair<int, int>(shiftedSatLeft, shiftedSat)) > 0) {
                    EV << "Ending Contact Sats: " << endl;
                    double startTime = contactStarts.at(std::pair<int, int>(shiftedSatLeft, shiftedSat));
                    double endTime = simTime().dbl();
                    contactPlan->addContact(startTime, endTime, shiftedSat, shiftedSatLeft, 1000, 1);
                    contactPlan->addContact(startTime, endTime, shiftedSatLeft,shiftedSat, 1000, 1);
                    contactPlan->addRange(startTime, endTime, shiftedSat, shiftedSatLeft, 0, 1);
                    contactStarts.erase(std::pair<int, int>(shiftedSatLeft, shiftedSat));
                    disconnectSatellites(sat, satLeft, isldirection::Direction::ISL_LEFT);
                }
            }
        }
        contactPlan->updateContactRanges();
        contactPlan->sortContactIdsBySrcByStartTime();
        contactPlan->printContactPlan();
    }
}

bool ContactPlanTopologyControl::isGroundStationContactValid(GroundStationRoutingBase *gs, SatelliteRoutingBase *sat){
    double distance = sat->getDistance(*gs);
    EV << "Distance: " << distance << " (KM)" << " GS: " << gs->getId() + 1 << " Sat: " << getShiftedSatelliteId(sat->getId()) + 1 << endl;
=======
bool ContactPlanTopologyControl::isGroundStationContactValid(GroundStation *gs, Satellite *sat) const {
    double distance = sat->getDistance(gs);
    EV << "Distance: " << distance << " (KM)"
       << " GS: " << gs->getId() + 1 << " Sat: " << getShiftedSatelliteId(sat->getId()) + 1 << endl;
>>>>>>> master:src/orbit/constellation/topologycontrol/contactplan/ContactPlanTopologyControl.cc
    return distance < maxRangeGs;
}

bool ContactPlanTopologyControl::isIslContactValid(Satellite *sat1, Satellite *sat2) const {
    double distance = sat1->getDistance(sat2);
    EV << "Distance: " << distance << " (KM)"
       << " Sat 1: " << getShiftedSatelliteId(sat1->getId()) + 1 << " Sat 2: " << getShiftedSatelliteId(sat2->getId()) + 1 << endl;
    return distance < maxRangeIsl;
}

<<<<<<< HEAD:src/topologycontrol/ContactPlanTopologyControl.cc

int ContactPlanTopologyControl::getShiftedSatelliteId(int satId) {
=======
int ContactPlanTopologyControl::getShiftedSatelliteId(int satId) const {
    int numGroundStations = m_groundstations.size();
>>>>>>> master:src/orbit/constellation/topologycontrol/contactplan/ContactPlanTopologyControl.cc
    return numGroundStations + satId + 1;
}

}  // namespace florasat
