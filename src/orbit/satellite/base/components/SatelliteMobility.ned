// SatelliteMobility.ned
// Author: Robin Ohs
// Version: 1.0

package flora.orbit.satellite.base.components;

simple SatelliteMobility {
    parameters:
        @class(SatelliteMobility);
        string subjectModule = default("^");
}