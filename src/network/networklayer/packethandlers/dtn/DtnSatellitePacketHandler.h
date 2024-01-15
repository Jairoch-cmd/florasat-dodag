/*
 * DtnSatellitePacketHandler.h
 *
 * Created on: Jun 16, 2023
 *     Author: Sebastian Montoya
 * Updated on: Jan 08, 2024
 *     Author: Robin Ohs
 */

#pragma once

#include <omnetpp.h>
#include <stdio.h>
#include <string.h>

#include <fstream>
#include <iomanip>

#include "inet/common/INETDefs.h"
#include "inet/common/Simsignals.h"
#include "mobility/INorad.h"
#include "mobility/NoradA.h"
#include "orbit/constellation/topologycontrol/dtn/DtnTopologyControl.h"
#include "routing/RoutingBase.h"
#include "routing_old/DtnRoutingHeader_m.h"
#include "routing_old/dtn/MsgTypes.h"
#include "routing_old/dtn/contactplan/ContactPlan.h"

using namespace omnetpp;

namespace florasat {

class DtnSatellitePacketHandler : public cSimpleModule {
   protected:
    int satIndex = -1;
    virtual void initialize(int stage) override;
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void handleMessage(cMessage* msg) override;

   private:
    int eid_;
    ContactPlan* contactTopology_;
    DtnTopologyControl* topology_control;
    double packetLoss_;
};

}  // namespace florasat
