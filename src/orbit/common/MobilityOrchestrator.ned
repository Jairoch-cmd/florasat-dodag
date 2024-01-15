// MobilityOrchestrator.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.orbit.common;

simple MobilityOrchestrator
{
    parameters:
        @class(MobilityOrchestrator);
        double update_interval @unit(s);
        @display("i=block/rightarrow");
}
