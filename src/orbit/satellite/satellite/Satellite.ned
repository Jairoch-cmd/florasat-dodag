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

package florasat.orbit.satellite.satellite;

import inet.node.contract.INetworkNode;
import inet.networklayer.common.InterfaceTable;
import inet.linklayer.acking.AckingWirelessInterface;

import florasat.core.mobility.NoradA;
import florasat.core.mobility.satellite.SatelliteMobility;

import florasat.LoRa.base.gateway.LoRaGWNic;
import florasat.orbit.satellite.packethandler.PacketHandler;
import florasat.orbit.satellite.isl.ISLAckingWirelessInterface;

module Satellite like INetworkNode
{
    parameters:
        @networkNode();
        *.interfaceTableModule = default(absPath(".interfaceTable"));
        *.routingTableModule = default(routingTableType != "" ? absPath(".routingTable") : "");
        *.energySourceModule = default(exists(energyStorage) ? absPath(".energyStorage") : "");
        @display("bgb=363,251");

    gates:
        inout groundLink;

    submodules:
        mobility: SatelliteMobility {
            @display("p=54,56");
        }

        NoradModule: NoradA {
            @display("p=153,56");
        }

        LoRaGWNic: LoRaGWNic {
            @display("p=54,161");
        }

        interfaceTable: InterfaceTable {
            @display("p=270,56");
        }

        ISLNic: ISLAckingWirelessInterface {
            @display("p=301,161");
        }

        packetHandler: PacketHandler {
            @display("p=181,161");
        }

    connections allowunconnected:
        // LoRa packet to and from the LoRaGWNic and the PacketHandler
        LoRaGWNic.upperLayerIn <-- packetHandler.lowerLayerLoRaOut;
        LoRaGWNic.upperLayerOut --> packetHandler.lowerLayerLoRaIn;

        // packet to and from the ISLNic and the PacketHandler
        ISLNic.upperLayerIn <-- packetHandler.lowerLayerISLOut;
        ISLNic.upperLayerOut --> packetHandler.lowerLayerISLIn;

        // packet to and from the GroundStation and the PacketHandler
        // uhf radio module to be implemented
        groundLink <--> packetHandler.lowerLayerGS;
}




