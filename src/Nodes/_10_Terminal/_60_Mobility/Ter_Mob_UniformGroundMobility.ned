package Nodes._10_Terminal._60_Mobility;

import inet.mobility.static.StationaryMobility;

//
// Initializes the initial positions of LoRa nodes based on a uniform
// distribution given a center point in latitude, longitude coordinates
// and a radius in degrees
//
simple Ter_Mob_UniformGroundMobility extends StationaryMobility
{
    parameters:
        @class(mobility::Ter_Mob_UniformGroundMobility);
        double centerLatitude = default(-15.0);
        double centerLongitude = default(-56.0);
        double deploymentRadius = default(200.0);
        initFromDisplayString = false;
        updateFromDisplayString = false;
        @display("i=block/cogwheel");
}
