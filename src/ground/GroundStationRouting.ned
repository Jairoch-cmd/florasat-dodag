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

package flora.ground;

import flora.ground.PacketGenerator;
import flora.routing_old.IRoutingBaseGs;
import flora.routing_old.RoutingBaseGs;
import flora.networklayer.Ipv4Interceptor;

module GroundStationRouting extends GroundStationRoutingBase
{
    parameters:
        string routerAddr;

    submodules:
        packetGenerator: PacketGenerator {
            @display("p=875,376;q=queue");
        };

        routing: <default("RoutingBaseGs")> like IRoutingBaseGs {
            @display("p=125,200");
        };

        ipv4Interceptor: Ipv4Interceptor {
            parameters:
                networkProtocolModule = "^.ipv4.ip";
                @display("p=950,376");
        };

    connections allowunconnected:
        packetGenerator.transportOut --> nl.in++;
        packetGenerator.transportIn <-- ipv4Interceptor.pgOut;

        //GROUNDLINK LINKS (GS TO SATELLITE)
        for i=0..numGroundLinks-1 {
            satelliteLink[i] <--> packetGenerator.satelliteLink[i];
        }

}