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

package flora.satellite;

import inet.node.inet.INetworkNode;
import flora.routing.ForwardingTable;
import flora.routing.IRoutingBase;
import flora.satellite.SatelliteRoutingBase;
import flora.satellite.PacketHandlerRouting;
import flora.satellite.packetprocessing.TagBasedPacketDelayer;
import inet.queueing.queue.DropTailQueue;

module SatelliteRouting extends SatelliteRoutingBase
{
    parameters:
        @class(satellite::SatelliteRouting);

    submodules:
        forwardingTable: ForwardingTable {
            @display("p=500,100");
        }

        packetHandler: PacketHandlerRouting {
            @display("p=700,100");
        }

        routing: <> like IRoutingBase {
            @display("p=500,300");
        }
        
		queue: DropTailQueue {
			@display("p=900,100");
		}

        packetDelayer[numGroundLinks+4]: TagBasedPacketDelayer {
            @display("p=900,300");
        }

    connections allowunconnected:
        
        // queueing
        packetHandler.out --> queue.in;
        queue.out --> packetHandler.in;

        // internal connections
        packetHandler.leftIn <-- leftIn;
        packetHandler.upIn <-- upIn;
        packetHandler.rightIn <-- rightIn;
        packetHandler.downIn <-- downIn;



        packetHandler.leftOut --> packetDelayer[40].in;
        packetDelayer[40].out --> leftIf.in;

        packetHandler.upOut --> packetDelayer[41].in;
        packetDelayer[41].out --> upIf.in;

        packetHandler.rightOut --> packetDelayer[42].in;
        packetDelayer[42].out --> rightIf.in;

        packetHandler.downOut --> packetDelayer[43].in;
        packetDelayer[43].out --> downIf.in;

        for i=0..numGroundLinks-1 {
            packetHandler.groundLinkIn[i] <-- groundLinkIn[i];
            packetHandler.groundLinkOut[i] --> packetDelayer[i].in;
            packetDelayer[i].out --> glIf.in[i];
        }
}