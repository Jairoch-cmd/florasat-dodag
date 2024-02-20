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

package florasat.dtn;

import florasat.core.mobility.ground.GroundStationMobility;
import florasat.dtn.Dtn;
import florasat.dtn.com.Com;
import florasat.traffic.DtnTrafficGenerator;
import florasat.ground.GroundStationRoutingBase;

module DtnGroundStationRouting extends GroundStationRoutingBase
{
    parameters:
        @class(ground::DtnGroundStationRouting);

    submodules:
        packetGenerator: DtnPacketGenerator {
            @display("p=100,500");
        };

        dtnTrafficGenerator: DtnTrafficGenerator {
            @display("p=500,500");
        };
        
        dtn: Dtn {
           @display("p=300,500");
        };
        
        com: Com {
        	@display("p=200,500");
        }

    connections allowunconnected:
        
        //GROUNDLINK LINKS (GS TO SATELLITE)
        for i=0..numGroundLinks-1 {
            satelliteLink[i] <--> com.satelliteLink[i];
        }
		
        packetGenerator.transportOut --> dtnTrafficGenerator.socketIn;
        packetGenerator.transportIn <-- dtnTrafficGenerator.socketOut;
        dtn.transportInOut <--> packetGenerator.dtnTransportInOut;
        com.dtnTransportOut --> dtn.comTransportIn;
        com.dtnTransportIn <-- dtn.comTransportOut;
}