/*
 * Sat_Dsl_Dlk.h
 *
 *  Created on: Nov 2, 2025
 *      Author: ylnner
 */

#ifndef NODES__20_SATELLITE_DSL__20_DATA_LINK_SAT_DSL_DLK_H_
#define NODES__20_SATELLITE_DSL__20_DATA_LINK_SAT_DSL_DLK_H_


#include "Global/Utilities/LayerForwarder.h"

#include <omnetpp.h>
using namespace omnetpp;

class Sat_Dsl_Dlk : public cSimpleModule
{
  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;

  public:
      void sendToConnectedGate(cMessage *msg, const char *gateName);
};


#endif /* NODES__20_SATELLITE_DSL__20_DATA_LINK_SAT_DSL_DLK_H_ */
