/*
 * ConstellationTopologyControl.cc
 *
 *  Created on: Oct 21, 2025
 *      Author: root
 */


#include "ConstellationTopologyControl.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <string>

using namespace inet;
using namespace omnetpp;
using namespace routing;

namespace topologycontrol {

Define_Module(ConstellationTopologyControl);

void ConstellationTopologyControl::initialize(int stage) {
    TopologyControlBase::initialize(stage);

    if (stage == INITSTAGE_LOCAL) {
        timeSliceInterval = par("timeSliceLength").doubleValue();
        timeSliceTimer = new ClockEvent("TimeSliceTimer");
        if (timeSliceInterval > 0) {
            scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
        }
    }
    
        else if (stage == INITSTAGE_PHYSICAL_LAYER) {
        EV_INFO << "Reserve for " << numSatellites << " sat routing bases" << endl;
        satRoutingBases.reserve(numSatellites);
        for (size_t i = 0; i < numSatellites; i++) {
            satRoutingBases.emplace_back(check_and_cast<routing::Base_Routing *>(getParentModule()->getSubmodule("satellite", i)->getSubmodule("net")->getSubmodule("routing")));
        }

        // If terminals exists
        try {
            if(getSystemModule()->findSubmodule("terminal", 0) != -1){
                EV << "Reserve for " << numLoraDevices << " lora devices " << endl;
                devicesRoutingBases.reserve(numLoraDevices);
                for (size_t i = 0; i < numLoraDevices; i++) {
                    devicesRoutingBases.emplace_back(check_and_cast<routing::Ter_Base_Routing *>(getParentModule()->getSubmodule("terminal", i)->getSubmodule("net")->getSubmodule("routing")));
                }
            }
        } catch (cRuntimeError& e) {
            EV << "Error terminals" << endl;
        }


        // if gs receiver exists
        /*try {
            if(getSystemModule()->findSubmodule("station", 0) != -1){
                EV << "Reserve for " << numGroundStations << " gs routing bases" << endl;
                gsRoutingBases.reserve(numGroundStations);
                for (size_t i = 0; i < numGroundStations; i++) {
                    gsRoutingBases.emplace_back(check_and_cast<routing::Ter_Base_Routing *>(getParentModule()->getSubmodule("station", i)->getSubmodule("net")->getSubmodule("routing")));
                }
            }

        }catch (cRuntimeError& e) {
            EV << "Error Station" << endl;
        }
        */

    }
}

void ConstellationTopologyControl::initTopology() {
    Enter_Method("initTopology");
    EV_INFO << "ConstellationTopologyControl::initTopology()" <<endl;

    topologyChanged = false;
    // create intra-plane and inter-plane ISL links and ground links

    updateIntraSatelliteLinks();
    updateInterSatelliteLinks();
    updateGroundstationLinks();
    updateLoraDevices();

    if (topologyChanged) {
        EV_INFO << "Entre topologyChanged: " << topologyChanged <<endl;
        trackTopologyChange();
        lastChange = simTime();
    }
}

void ConstellationTopologyControl::handleMessage(cMessage *msg) {
    Enter_Method("handleMessage");
    if (msg == timeSliceTimer) {
        EV_INFO << "Handle timeSliceTimer at " << simTime() << endl;
        EV_DEBUG << "Handle timeSliceTimer at " << simTime() << endl;
        topologyChangeByTimeSliceTimer = true;
        trackTopologyChange();
        topologyChangeByTimeSliceTimer = false;
        cancelClockEvent(timeSliceTimer);
        scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
    } else {
        EV_INFO << "TopologyControlBase::handleMessage(msg)" <<endl;
        TopologyControlBase::handleMessage(msg);
    }
};


bool ConstellationTopologyControl::isStillConnectedAt(int gsId, int satId, simtime_t offset, bool isGS) {
    Enter_Method("isStillConnectedAt");
    // check if update occurs until then
    simtime_t now = simTime();
    simtime_t time = now + offset;

    simtime_t timeSliceTime = timeSliceTimer->getArrivalTime();
    simtime_t updateTime = updateTimer->getArrivalTime();

    if ((timeSliceTime > time) && updateTime > time) {
        return true;
    }

    // auto gs = getGroundstationInfo(gsId);
    //auto ref = isGS ? getGroundstationInfo(gsId) : getDeviceInfo(gsId);

    auto sat = getSatellite(satId);
    if (isGS){
        auto gs = getGroundstationInfo(gsId);
        double fElevation = sat->getFutureElevation(*gs, offset);
        //double fElevation = sat->getFutureElevation((check_and_cast<Sta *>(gs))->getSubmodule("mobility"), offset);
        /*double fElevation = sat->getFutureElevation(
            *check_and_cast<core::PositionAwareBase*>(
                (check_and_cast<Sta *>(gs))->getSubmodule("mobility")
            ),
            offset
        );*/

        return fElevation >= minimumElevation;
    }else{
        auto dev = getDeviceInfo(gsId);
        double fElevation = sat->getFutureElevation(*dev, offset);
        /*double fElevation = sat->getFutureElevation(
                    *check_and_cast<core::PositionAwareBase*>(
                        (check_and_cast<Ter *>(dev))->getSubmodule("mob")
                    ),
                    offset
        );*/
        return fElevation >= minimumElevation;
    }

    // EV_DEBUG << "Current: " << sat->getElevation(*gs) << "; Future: " << fElevation << ";" << endl;

}


void ConstellationTopologyControl::updateIntraSatelliteLinks() {
    Enter_Method("updateIntraSatelliteLinks");
    // if intra-plane ISL is not enabled/available
    if (intraPlaneIslDisabled) return;
    
    // iterate over planes
    for (size_t plane = 0; plane < planeCount; plane++) {
        int planeStart = static_cast<int>(plane) * satsPerPlane;
        if (planeStart >= numSatellites) {
            break;
        }
        int planeEndExclusive = allowUnevenPlanes
                                     ? std::min(planeStart + satsPerPlane, numSatellites)
                                     : (planeStart + satsPerPlane);

        for (int index = planeStart; index < planeEndExclusive; index++) {
            Sat *curSat = satellites.at(index);
            ASSERT(curSat != nullptr);

            int nextId = (index + 1 >= planeEndExclusive) ? planeStart : index + 1;
            Sat *otherSat = satellites.at(nextId);
            ASSERT(otherSat != nullptr);

            // connect the satellites
            connectSatellites(curSat, otherSat, isldirection::ISLDirection::UP);
        }
    }
}

void ConstellationTopologyControl::updateInterSatelliteLinks() {
    Enter_Method("updateInterSatelliteLinks");
    // if inter-plane ISL is not enabled/available
    if (interPlaneIslDisabled) return;

    switch (walkerType) {
        case WalkerType::DELTA:
            updateISLInWalkerDelta();
            break;
        case WalkerType::STAR:
            updateISLInWalkerStar();
            break;
        default:
            error("Error in ConstellationTopologyControl::updateInterSatelliteLinks(): Unexpected WalkerType '%s'.", to_string(walkerType).c_str());
    }
}

void ConstellationTopologyControl::updateISLInWalkerDelta() {
    for (size_t index = 0; index < numSatellites; index++) {
        Sat *curSat = satellites.at(index);
        ASSERT(curSat != nullptr);

        // sat (o, i) = i-th sat in plane o
        // F = interplanefacing angle
        int satPlane = curSat->getPlane();
        Sat *rightSat = (satPlane != planeCount - 1)
                                             ? findSatByPlaneAndNumberInPlane(satPlane + 1, curSat->getNumberInPlane())
                                             : findSatByPlaneAndNumberInPlane(0, (curSat->getNumberInPlane() + interPlaneSpacing) % satsPerPlane);
        // SatelliteRoutingBase *rightSat = findSatByPlaneAndNumberInPlane((satPlane + 1) % planeCount, curSat->getNumberInPlane());
        if (rightSat == nullptr) {
            continue;
        }
        connectSatellites(curSat, rightSat, isldirection::ISLDirection::RIGHT);
        // if (curSat->isAscending()) {
        //     // if next plane partner is descending, connection is not possible
        //     if (rightSat->isDescending()) {
        //         // // if we were connected to that satellite on right
        //         // if (curSat->hasRightSat() && curSat->getRightSatId() == rightSat->getId()) {
        //         //     disconnectSatellites(curSat, rightSat, isldirection::ISLDirection::RIGHT);
        //         // }
        //         // // if we were connected to that satellite on left
        //         // else if (curSat->hasLeftSat() && curSat->getLeftSatId() == rightSat->getId()) {
        //         //     disconnectSatellites(curSat, rightSat, isldirection::ISLDirection::LEFT);
        //         // }
        //     } else {
        //     }
        //     connectSatellites(curSat, rightSat, isldirection::ISLDirection::RIGHT);
        // }
        // // sat ist descending
        // else {
        //     // if next plane partner is not descending, connection is not possible
        //     if (rightSat->isAscending()) {
        //         // // if we were connected to that satellite on right
        //         // if (curSat->hasLeftSat() && curSat->getLeftSatId() == rightSat->getId()) {
        //         //     disconnectSatellites(curSat, rightSat, isldirection::ISLDirection::LEFT);
        //         // }
        //         // // if we were connected to that satellite on right
        //         // else if (curSat->hasRightSat() && curSat->getRightSatId() == rightSat->getId()) {
        //         //     disconnectSatellites(curSat, rightSat, isldirection::ISLDirection::RIGHT);
        //         // }
        //     } else {
        //     }
        //     connectSatellites(curSat, rightSat, isldirection::ISLDirection::LEFT);
        // }
    }
}

void ConstellationTopologyControl::updateISLInWalkerStar() {

    EV_INFO << "ConstellationTopologyControl::updateISLInWalkerStar "<<endl;
    EV << "numSatellites: " << numSatellites <<endl;
    EV << "planeCount: "<< planeCount <<endl;
    for (size_t index = 0; index < numSatellites; index++) {
        EV_INFO << "---------------------"<<endl;
        Sat *curSat = satellites.at(index);
        EV << "curSat: " << curSat->getId() << " - "<< index <<endl;
        EV_INFO << "1 -" <<endl;
        ASSERT(curSat != nullptr);
        int satPlane = curSat->getPlane();
        EV << "satPlane: "<< satPlane <<endl;

        bool isLastPlane = satPlane == planeCount - 1;

        // if last plane stop because we reached the seam
        if (isLastPlane)
            break;
        int rightIndex = (index + satsPerPlane) % numSatellites;
        Sat *nextPlaneSat = satellites.at(rightIndex);
        EV << "nextPlaneSat: " << nextPlaneSat->getId() << " - "<< rightIndex <<endl;
        EV_INFO << "2 -" <<endl;
        ASSERT(nextPlaneSat != nullptr);

        // if inter-plane isl is disabled for any satellite, just check to disconnect them
        bool curSatIsAscending = curSat->isAscending();
        bool nextPlaneSatIsAscending = nextPlaneSat->isAscending();
        if (!curSat->isInterPlaneISLEnabled() || !nextPlaneSat->isInterPlaneISLEnabled() || curSatIsAscending != nextPlaneSatIsAscending) {
            EV_INFO << "3 -" <<endl;
            // if we were connected to that satellite on right
            if (curSat->hasRightSat() && curSat->getRightSatId() == nextPlaneSat->getId()) {
                disconnectSatellites(curSat, nextPlaneSat, isldirection::ISLDirection::RIGHT);
            }
            // if we were connected to that satellite on left
            else if (curSat->hasLeftSat() && curSat->getLeftSatId() == nextPlaneSat->getId()) {
                disconnectSatellites(curSat, nextPlaneSat, isldirection::ISLDirection::LEFT);
            }
        }
        // sats are moving up
        else if (curSatIsAscending) {
            EV_INFO << "4 -" <<endl;
            connectSatellites(curSat, nextPlaneSat, isldirection::ISLDirection::RIGHT);
        }
        // sats are moving down
        else {
            EV_INFO << "5 -" <<endl;
            connectSatellites(curSat, nextPlaneSat, isldirection::ISLDirection::LEFT);
        }
    }
    EV_INFO << "End ConstellationTopologyControl::updateISLInWalkerStar" <<endl;
}

void ConstellationTopologyControl::updateGroundstationLinks() {
    Enter_Method("updateGroundstationLinks");
    // iterate over groundstations
    for (size_t gsId = 0; gsId < numGroundStations; gsId++) {
        Sta *gs = groundStations.at(gsId);
        ASSERT(gs != nullptr);
        for (size_t satId = 0; satId < numSatellites; satId++) {
            Sat *sat = satellites.at(satId);

            ASSERT(sat != nullptr);

            bool isOldConnection = gs->isConnectedTo(satId);
            double elevation = sat->getElevation(*gs);

            // Debug: print elevation for GS 5 at first update
            if (gsId == 5 && simTime() < 10) {
                EV_DETAIL << "t=" << simTime() << " GS5-Sat" << satId << " elev=" << elevation << endl;
            }

            // if is not in range continue with next sat
            if (elevation < minimumElevation) {
                // if they were previous connected, delete that connection
                if (isOldConnection) {
                    GsSatConnection &connection = gsSatConnections.at(std::pair<int, int>(gsId, satId));
                    cGate *uplink = gs->getOutputGate(connection.gsGateIndex);
                    cGate *downlink = sat->getOutputGate(isldirection::ISLDirection::GROUNDLINK, connection.satGateIndex).first;
                    deleteChannel(uplink);
                    deleteChannel(downlink);
                    gsSatConnections.erase(std::pair<int, int>(gsId, satId));
                    gs->removeSatellite(satId);
                    topologyChanged = true;
                }
                // in all cases continue with next sat
                continue;
            }
            double delay = sat->getDistance(*gs) * groundlinkDelay;

            // if they were previous connected, update channel with new delay
            if (isOldConnection) {
                GsSatConnection &connection = gsSatConnections.at(std::pair<int, int>(gsId, satId));
                cGate *uplinkO = gs->getOutputGate(connection.gsGateIndex);
                cGate *uplinkI = gs->getInputGate(connection.gsGateIndex);
                cGate *downlinkO = sat->getOutputGate(isldirection::ISLDirection::GROUNDLINK, connection.satGateIndex).first;
                cGate *downlinkI = sat->getInputGate(isldirection::ISLDirection::GROUNDLINK, connection.satGateIndex).first;
                updateOrCreateChannel(uplinkO, downlinkI, delay, groundlinkDatarate);
                updateOrCreateChannel(downlinkO, uplinkI, delay, groundlinkDatarate);
            }
            // they were not previous connected, create new channel between gs and sat
            else {
                int freeIndexGs = -1;
                int connectedCount = 0;
                for (size_t i = 0; i < numGroundLinks; i++) {
                    cGate *gate = gs->getOutputGate(i);
                    if (!gate->isConnectedOutside()) {
                        freeIndexGs = i;
                        break;
                    } else {
                        connectedCount++;
                    }
                }
                if (freeIndexGs == -1) {
                    std::stringstream ss;
                    ss << "No free gs gate index found. GS " << gsId
                       << ": numGroundLinks=" << numGroundLinks
                       << ", connectedGates=" << connectedCount
                       << ", trackedSats=" << gs->getSatellites().size();
                    error("%s", ss.str().c_str());
                }

                int freeIndexSat = -1;
                for (size_t i = 0; i < numGroundLinks; i++) {
                    const cGate *gate = sat->getOutputGate(isldirection::ISLDirection::GROUNDLINK, i).first;
                    if (!gate->isConnectedOutside()) {
                        freeIndexSat = i;
                        break;
                    }
                }
                if (freeIndexSat == -1) {
                    error("No free sat gate index found.");
                }

                cGate *uplinkO = gs->getOutputGate(freeIndexGs);
                cGate *uplinkI = gs->getInputGate(freeIndexGs);
                cGate *downlinkO = sat->getOutputGate(isldirection::ISLDirection::GROUNDLINK, freeIndexSat).first;
                cGate *downlinkI = sat->getInputGate(isldirection::ISLDirection::GROUNDLINK, freeIndexSat).first;
                updateOrCreateChannel(uplinkO, downlinkI, delay, groundlinkDatarate);
                updateOrCreateChannel(downlinkO, uplinkI, delay, groundlinkDatarate);

                gsSatConnections.emplace(std::pair<int, int>(gsId, satId), GsSatConnection(gsId, satId, freeIndexGs, freeIndexSat));
                gs->addSatellite(satId);
                topologyChanged = true;
            }
        }
    }
}

void ConstellationTopologyControl::updateLoraDevices(){
    Enter_Method("updateLoraDevices");

    // iterate over lora nodes
    for (size_t loraId = 0; loraId < numLoraDevices; loraId++){
        Ter *ld = loraDevices.at(loraId);

        ASSERT(ld != nullptr);
        for (size_t satId = 0; satId < numSatellites; satId++){
            Sat *sat = satellites.at(satId);
            ASSERT(sat != nullptr);

            bool isOldConnection = ld->isConnectedTo(satId);
            //UniformGroundMobility * mobility = lp->getMobility();
            if ( sat->getElevation(*ld) < minimumElevation){
                if (isOldConnection){
                    GsSatConnection &connection = deviceSatConnections.at(std::pair<int, int>(loraId, satId));
                    deviceSatConnections.erase(std::pair<int, int>(loraId, satId));

                    ld->removeSatellite(satId);
                    topologyChanged = true;
                }
                continue;
            }

            double delay = sat->getDistance(*ld) * groundlinkDelay;
            // if they were previous connected, update channel with new delay
            if (isOldConnection) {
                /*GsSatConnection &connection = deviceSatConnections.at(std::pair<int, int>(loraId, satId));
                cGate *uplinkO              = ld->getOutputGate(connection.gsGateIndex);
                cGate *uplinkI              = ld->getInputGate(connection.gsGateIndex);
                cGate *downlinkO            = sat->getOutputGate(isldirection::ISLDirection::GROUNDLINK, connection.satGateIndex).first;
                cGate *downlinkI            = sat->getInputGate(isldirection::ISLDirection::GROUNDLINK, connection.satGateIndex).first;
                updateOrCreateChannel(uplinkO, downlinkI, delay, groundlinkDatarate);
                updateOrCreateChannel(downlinkO, uplinkI, delay, groundlinkDatarate);*/
            }else{
                int freeIndexLora = 1;
                int freeIndexSat  = 1;
                deviceSatConnections.emplace(std::pair<int, int>(loraId, satId), GsSatConnection(loraId, satId, freeIndexLora, freeIndexSat));
                EV << "Previous to  load Satellite satId: " << satId<< endl;
                ld->addSatellite(satId);
                topologyChanged = true;

            }
        }
    }

}


void ConstellationTopologyControl::updateTopology() {
    Enter_Method("updateTopology");
    if (simTime() <= lastChange) {
        EV_DEBUG << "Topology was already changed at this time." << endl;
        return;
    }
    EV_DEBUG << "Check Topo for update." << endl;
    //core::Timer timer = core::Timer();
    topologyChanged = false;
    // update inter-plane ISL links and ground links
    updateInterSatelliteLinks();
    ////// ACHF
    updateLoraDevices();
    updateGroundstationLinks();

    //EV_INFO << "TC: Calculation took " << timer.getTime() / 1000 / 1000 << "ms" << endl;
    // if there was any change to the topology, track current contacts
    if (topologyChanged) {
        EV_INFO << "topologyChanged is true" <<endl;
        trackTopologyChange();
        lastChange = simTime();
        if (timeSliceInterval > 0) {
            cancelClockEvent(timeSliceTimer);
            scheduleClockEventAfter(timeSliceInterval, timeSliceTimer);
        }
    }
}

void ConstellationTopologyControl::trackTopologyChange() {
    Enter_Method("trackTopologyChange");
    EV_INFO << "Topology change at " << simTime() << "; Topology changed: " << !topologyChangeByTimeSliceTimer << endl;


    // update connection matrix
    if (!topologyChangeByTimeSliceTimer) {
        EV_INFO << "Calculates costMatrix" << endl;

        costMatrix =
            routing::core::dspa::buildShortestPathCostMatrix(
                numSatellites,
                satellites
            );

        /*
         * The physical topology and the cost matrix are now updated.
         * Build one global DODAG for every Ground Station before
         * notifying the satellite routing modules.
         */
        rebuildGroundStationDodags();
    }


    // notify routing module about topology change.
    // Not all algorithms are required to react to this, if they are purely dynamic.
    // This call can be used to simulate pre-planned routing tables.
    Timer timer = Timer();
    for (auto satBase : satRoutingBases) {
        satBase->handleTopologyChange(!topologyChangeByTimeSliceTimer);
    }
    EV_INFO << "Sat TopoChange took " << timer.getTime() / 1000 / 1000 << "ms" << endl;


    Timer timer3 = Timer();
    for (auto deviceBase : devicesRoutingBases) {
        EV << "auto deviceBase : devicesRoutingBases" <<endl;
        deviceBase->handleTopologyChangeDevices(!topologyChangeByTimeSliceTimer);
    }
    EV << "Devices TopoChange took " << timer3.getTime() / 1000 / 1000 << "ms" << endl;

    Timer timer2 = Timer();
    for (auto gsBase : gsRoutingBases) {
        gsBase->handleTopologyChange(!topologyChangeByTimeSliceTimer);
    }
    EV << "Gs TopoChange took " << timer2.getTime() / 1000 / 1000 << "ms" << endl;
    
}


int ConstellationTopologyControl::getDodagParent(
    int gsId,
    int satId
) const {
    if (gsId < 0 ||
        gsId >= static_cast<int>(dodagParentByGs.size())) {
        return -1;
    }

    if (satId < 0 ||
        satId >= static_cast<int>(dodagParentByGs[gsId].size())) {
        return -1;
    }

    return dodagParentByGs[gsId][satId];
}

int ConstellationTopologyControl::getDodagRank(
    int gsId,
    int satId
) const {
    if (gsId < 0 ||
        gsId >= static_cast<int>(dodagRankByGs.size())) {
        return INT_MAX;
    }

    if (satId < 0 ||
        satId >= static_cast<int>(dodagRankByGs[gsId].size())) {
        return INT_MAX;
    }

    return dodagRankByGs[gsId][satId];
}



bool ConstellationTopologyControl::findDirectionToNeighbor(
    Sat *satellite,
    int neighborId,
    isldirection::ISLDirection& direction
) const {
    if (satellite == nullptr) {
        return false;
    }

    if (satellite->hasLeftSat() &&
        satellite->getLeftSatId() == neighborId) {

        direction = isldirection::ISLDirection::LEFT;
        return true;
    }

    if (satellite->hasRightSat() &&
        satellite->getRightSatId() == neighborId) {

        direction = isldirection::ISLDirection::RIGHT;
        return true;
    }

    if (satellite->hasUpSat() &&
        satellite->getUpSatId() == neighborId) {

        direction = isldirection::ISLDirection::UP;
        return true;
    }

    if (satellite->hasDownSat() &&
        satellite->getDownSatId() == neighborId) {

        direction = isldirection::ISLDirection::DOWN;
        return true;
    }

    return false;
}

bool ConstellationTopologyControl::colorSatelliteLink(
    int satelliteId,
    int parentSatelliteId,
    const char *color,
    int width,
    const char *style
) {
    if (satelliteId < 0 ||
        satelliteId >= numSatellites ||
        parentSatelliteId < 0 ||
        parentSatelliteId >= numSatellites) {

        return false;
    }

    Sat *satellite = getSatellite(satelliteId);
    Sat *parent = getSatellite(parentSatelliteId);

    if (satellite == nullptr || parent == nullptr) {
        return false;
    }

    isldirection::ISLDirection direction;

    if (!findDirectionToNeighbor(
            satellite,
            parentSatelliteId,
            direction)) {

        EV_WARN << "[DODAG VISUALIZATION] Satellite "
                << satelliteId
                << " is not connected directly to parent "
                << parentSatelliteId
                << endl;

        return false;
    }

    cGate *satelliteOut =
        satellite->getOutputGate(direction).first;

    if (satelliteOut == nullptr ||
        !satelliteOut->isConnectedOutside()) {

        return false;
    }

    cChannel *forwardChannel =
        satelliteOut->getChannel();

    if (forwardChannel != nullptr) {
        cDisplayString& display =
            forwardChannel->getDisplayString();

        display.setTagArg("ls", 0, color);

        std::string widthText =
            std::to_string(width);

        display.setTagArg(
            "ls",
            1,
            widthText.c_str()
        );

        display.setTagArg("ls", 2, style);
    }



    EV_INFO << "[DODAG VISUALIZATION] Colored link "
            << satelliteId
            << " -> "
            << parentSatelliteId
            << " with color "
            << color
            << endl;

    return true;
}

void ConstellationTopologyControl::resetDodagVisualization()
{
    const isldirection::ISLDirection directions[] = {
        isldirection::ISLDirection::LEFT,
        isldirection::ISLDirection::RIGHT,
        isldirection::ISLDirection::UP,
        isldirection::ISLDirection::DOWN
    };

    for (int satId = 0;
         satId < numSatellites;
         satId++) {

        Sat *satellite = getSatellite(satId);

        if (satellite == nullptr) {
            continue;
        }

        for (const auto direction : directions) {
            cGate *outGate =
                satellite->getOutputGate(direction).first;

            if (outGate == nullptr ||
                !outGate->isConnectedOutside()) {

                continue;
            }

            cChannel *channel =
                outGate->getChannel();

            if (channel == nullptr) {
                continue;
            }

            cDisplayString& display =
                channel->getDisplayString();

            display.setTagArg("ls", 0, "black");
            display.setTagArg("ls", 1, "1");
            display.setTagArg("ls", 2, "solid");
        }
    }
}

void ConstellationTopologyControl::visualizeDodag(
    int gsId,
    const char *color,
    const char *style
) {
    if (!dodagVisualizationEnabled) {
        return;
    }

    if (gsId < 0 ||
        gsId >= static_cast<int>(dodagParentByGs.size())) {

        EV_WARN << "[DODAG VISUALIZATION] Invalid GS ID: "
                << gsId
                << endl;

        return;
    }

    EV_INFO << "[DODAG VISUALIZATION] Drawing DODAG for GS "
            << gsId
            << " using color "
            << color
            << endl;

    for (int satId = 0;
         satId < numSatellites;
         satId++) {

        int rank =
            dodagRankByGs[gsId][satId];

        int parentId =
            dodagParentByGs[gsId][satId];

        if (rank == INT_MAX) {
            continue;
        }

        if (parentId < 0) {
            /*
             * Si tiene Rank válido y no tiene parent satelital,
             * es un satélite conectado directamente a la GS.
             */
            colorGroundStationLink(
                gsId,
                satId,
                color,
                2,
                style
            );

            continue;
        }

        colorSatelliteLink(
            satId,
            parentId,
            color,
            2,
            style
        );
    }
}


void ConstellationTopologyControl::rebuildGroundStationDodags() {
    EV << "ConstellationTopologyControl::rebuildGroundStationDodags()"
       << endl;

    dodagParentByGs.assign(
        numGroundStations,
        std::vector<int>(numSatellites, -1)
    );

    dodagRankByGs.assign(
        numGroundStations,
        std::vector<int>(numSatellites, INT_MAX)
    );

    for (int gsId = 0;
         gsId < numGroundStations;
         gsId++) {

        buildDodagForGroundStation(gsId);
    }

    if (dodagVisualizationEnabled) {
        resetDodagVisualization();

        const char *dodagColors[] = {
            "green",
            "orange",
            "blue",
            "red",
            "purple",
            "cyan"
        };

        const int numberOfColors =
            sizeof(dodagColors) / sizeof(dodagColors[0]);

        for (int gsId = 0;
             gsId < numGroundStations;
             gsId++) {

            const char *color =
                dodagColors[gsId % numberOfColors];

            const char *style =
                (gsId == 0) ? "solid" : "dashed";

            visualizeDodag(
                gsId,
                color,
                style
            );
        }
    }

    EV << "[GLOBAL DODAG] Rebuilt "
       << numGroundStations
       << " Ground-Station-oriented DODAG(s) at time "
       << simTime()
       << endl;
}

bool ConstellationTopologyControl::colorGroundStationLink(
    int gsId,
    int satelliteId,
    const char *color,
    int width,
    const char *style
) {
    auto connectionIt =
        gsSatConnections.find({gsId, satelliteId});

    if (connectionIt == gsSatConnections.end()) {
        EV_WARN << "[DODAG VISUALIZATION] No ground link between GS "
                << gsId << " and satellite " << satelliteId << endl;
        return false;
    }

    const GsSatConnection& connection = connectionIt->second;

    Sat *satellite = getSatellite(satelliteId);
    Sta *groundStation = getGroundstationInfo(gsId);

    if (satellite == nullptr || groundStation == nullptr) {
        return false;
    }

    /*
     * Canal de bajada: satélite -> Ground Station.
     */
    cGate *satelliteOut =
        satellite->getOutputGate(
            isldirection::ISLDirection::GROUNDLINK,
            connection.satGateIndex
        ).first;

    if (satelliteOut == nullptr ||
        !satelliteOut->isConnectedOutside()) {
        return false;
    }

    cChannel *channel = satelliteOut->getChannel();

    if (channel == nullptr) {
        return false;
    }

    std::string widthText = std::to_string(width);

    cDisplayString& display = channel->getDisplayString();
    display.setTagArg("ls", 0, color);
    display.setTagArg("ls", 1, widthText.c_str());
    display.setTagArg("ls", 2, style);

    EV_INFO << "[DODAG VISUALIZATION] Colored GS link "
            << satelliteId << " -> GS " << gsId << endl;

    return true;
}



void ConstellationTopologyControl::buildDodagForGroundStation(
    int gsId
) {
    EV << "ConstellationTopologyControl::buildDodagForGroundStation()"
       << " gsId = "
       << gsId
       << endl;

    Sta *gsInfo = getGroundstationInfo(gsId);

    if (gsInfo == nullptr) {
        EV << "[GLOBAL DODAG] GS "
           << gsId
           << " information is unavailable"
           << endl;

        return;
    }

    /*
     * These are the satellites with a direct physical connection
     * to this Ground Station.
     */
    const std::set<int>& accessSatellites =
        gsInfo->getSatellites();

    if (accessSatellites.empty()) {
        EV << "[GLOBAL DODAG] GS "
           << gsId
           << " has no visible satellites at time "
           << simTime()
           << endl;

        return;
    }

    /*
     * For every satellite directly connected to the GS, execute
     * Dijkstra once over the constellation.
     *
     * Each satellite in the constellation will later select the
     * access satellite that produces the lowest total cost.
     */
    for (int accessSatId : accessSatellites) {
        if (accessSatId < 0 ||
            accessSatId >= numSatellites) {
            continue;
        }

        Sat *accessSatellite =
            getSatellite(accessSatId);

        if (accessSatellite == nullptr) {
            continue;
        }

        /*
         * Cost of the final satellite-to-GS connection.
         */
        int groundLinkCost =
            static_cast<int>(
                std::round(
                    accessSatellite->getDistance(*gsInfo)
                )
            );

        /*
         * Run Dijkstra with the GS-visible satellite as source.
         */
        routing::core::dspa::DijkstraResultFull result =
            routing::core::dspa::runDijkstraFull(
                costMatrix,
                accessSatId
            );

        for (int currentSatId = 0;
             currentSatId < numSatellites;
             currentSatId++) {

            int islCost =
                result.nodes[currentSatId].distance;

            if (islCost == INT_MAX) {
                continue;
            }

            long long candidateRank =
                static_cast<long long>(islCost) +
                static_cast<long long>(groundLinkCost);

            if (candidateRank >= INT_MAX) {
                continue;
            }

            /*
             * Another access satellite may already have produced
             * a lower-cost route for this same GS.
             */
            if (candidateRank >=
                dodagRankByGs[gsId][currentSatId]) {
                continue;
            }

            dodagRankByGs[gsId][currentSatId] =
                static_cast<int>(candidateRank);

            /*
             * A GS-visible satellite is a root satellite of this
             * Ground-Station-oriented DODAG. It sends directly
             * through the ground link and has no satellite parent.
             */
            if (currentSatId == accessSatId) {
                dodagParentByGs[gsId][currentSatId] = -1;

                continue;
            }

            /*
             * Since Dijkstra was executed from accessSatId,
             * reconstructPath() returns:
             *
             * [accessSat, ..., currentSat]
             *
             * Therefore, the satellite immediately before
             * currentSat in this path is its next hop when moving
             * back toward the GS.
             */
            std::vector<int> path =
                routing::core::dspa::reconstructPath(
                    result,
                    currentSatId
                );

            if (path.size() < 2) {
                dodagParentByGs[gsId][currentSatId] = -1;
                dodagRankByGs[gsId][currentSatId] = INT_MAX;

                continue;
            }

            int parentSat =
                path[path.size() - 2];

            dodagParentByGs[gsId][currentSatId] =
                parentSat;
        }
    }

    EV << "[GLOBAL DODAG] GS "
       << gsId
       << " DODAG constructed using "
       << accessSatellites.size()
       << " access satellite(s)"
       << endl;

    /*
     * Temporary debug output.
     */
    for (int currentSatId = 0;
         currentSatId < numSatellites;
         currentSatId++) {

        int rank =
            dodagRankByGs[gsId][currentSatId];

        int parent =
            dodagParentByGs[gsId][currentSatId];

        if (rank == INT_MAX) {
            EV << "[GLOBAL DODAG] GS = "
               << gsId
               << ", sat = "
               << currentSatId
               << ", unreachable"
               << endl;
        } else {
            EV << "[GLOBAL DODAG] GS = "
               << gsId
               << ", sat = "
               << currentSatId
               << ", parent = "
               << parent
               << ", rank = "
               << rank
               << endl;
        }
    }
}

ConstellationTopologyControl::~ConstellationTopologyControl() {
    //cancelAndDeleteClockEvent(timeSliceTimer);
}

}
