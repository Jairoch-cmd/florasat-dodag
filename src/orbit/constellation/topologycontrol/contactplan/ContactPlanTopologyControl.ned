// DynamicTopologyControl.ned
// Author: Sebastian Montoya
// Version: 1.0

package florasat.orbit.constellation.topologycontrol.contactplan;

import florasat.orbit.constellation.topologycontrol.TopologyControlBase;

simple ContactPlanTopologyControl extends TopologyControlBase
{
    parameters:
        @class(ContactPlanTopologyControl);
        int maxRangeIsl = default(7000);
        int maxRangeGs = default(5000);
}