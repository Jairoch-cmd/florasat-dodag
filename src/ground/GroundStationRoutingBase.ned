//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

package florasat.ground;

import florasat.ground.station.components.GroundStationMobility;

import inet.node.inet.StandardHost;

module GroundStationRoutingBase extends StandardHost
{
    parameters:
        forwarding = true;
        hasIpv4 = true;
        numEthInterfaces = default(1);
        @class(ground::GroundStationRoutingBase);
        @display("i=device/receiverdish");
        int numGroundLinks = default(40);
        
    
    gates:
        inout satelliteLink[numGroundLinks] @labels(EtherFrame-conn);
        
    submodules:
        groundstation_mobility: GroundStationMobility {
            @display("p=125,400");
        };
}