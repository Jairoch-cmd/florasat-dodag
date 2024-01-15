// SatelliteMobility.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.core.mobility.satellite;

simple SatelliteMobility {
    parameters:
        @class(SatelliteMobility);
        string subjectModule = default("^");
}