/*
 * SatelliteDataLinkLayer_DSL.h
 *
 *  Created on: Nov 2, 2025
 *      Author: ylnner
 */

#ifndef NODES__20_SATELLITE_DSL__20_DATA_LINK_SATELLITEDATALINKLAYER_DSL_H_
#define NODES__20_SATELLITE_DSL__20_DATA_LINK_SATELLITEDATALINKLAYER_DSL_H_


#include "Global/Utilities/LayerForwarder.h"

#include <omnetpp.h>
using namespace omnetpp;

class SatelliteDataLinkLayer_DSL : public cSimpleModule
{
  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;

  public:
      void sendToConnectedGate(cMessage *msg, const char *gateName);
};


#endif /* NODES__20_SATELLITE_DSL__20_DATA_LINK_SATELLITEDATALINKLAYER_DSL_H_ */
