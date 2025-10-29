/*
 * Ter_Mob_UniformGroundMobility.h
 *
 *  Created on: Oct 21, 2025
 *      Author: root
 */

#ifndef NODES__10_TERMINAL__60_MOBILITY_TER_MOB_UNIFORMGROUNDMOBILITY_H_
#define NODES__10_TERMINAL__60_MOBILITY_TER_MOB_UNIFORMGROUNDMOBILITY_H_

#include <omnetpp.h>

#include "inet/mobility/static/StationaryMobility.h"

using namespace inet;

//-----------------------------------------------------
// Class: UniformGroundMobility
//
// Positions a LoRa node on ground at a specific lat/long
//-----------------------------------------------------
namespace mobility {
class Ter_Mob_UniformGroundMobility : public StationaryMobility {
   public:
    Ter_Mob_UniformGroundMobility();

    double getLongitude() const;
    double getLatitude() const;
    virtual Coord& getCurrentPosition() override;

    // returns the Euclidean distance from ground station to reference point - Implemented by Aiden Valentine
    virtual double getDistance(const double& refLatitude, const double& refLongitude, const double& refAltitude = -9999) const;

   protected:
    virtual void initialize(int) override;
    virtual void setInitialPosition() override;

    double latitude, longitude;              // Geographic coordinates
    double centerLatitude, centerLongitude;  // Central reference point
    double deploymentRadius;                 // Radius in degrees
    double mapx, mapy;                       // size of canvas map
};
}


#endif /* NODES__10_TERMINAL__60_MOBILITY_TER_MOB_UNIFORMGROUNDMOBILITY_H_ */
