// SatelliteMobility.ned
// Author: Robin Ohs
// Version: 1.0

package flora.orbit.satellite.components;

simple SatelliteMobility {
    parameters:
        @class(SatelliteMobility);
        string subjectModule = default("^");
}