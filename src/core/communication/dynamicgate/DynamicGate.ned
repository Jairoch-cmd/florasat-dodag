// DynamicGate.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.core.communication.dynamicgate;

module DynamicGate
{
    parameters:
        @class(DynamicGate);
        string subjectModule = default("^");
        string name;
        int limit = default(-1);
        double switchingTime @unit(s);
        int packetCapacity;
        int y_offset = default(0);

    submodules:
        
}

