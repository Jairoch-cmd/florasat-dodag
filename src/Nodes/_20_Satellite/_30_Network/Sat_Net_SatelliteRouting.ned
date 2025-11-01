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

package Nodes._20_Satellite._30_Network;


//import inet.node.inet.INetworkNode;
//import Global.Base._30_Network.IRoutingBase;
//import Nodes._20_Satellite.Sat.h;
//import Nodes._20_Satellite._30_Network.Sat_Net_PacketHandler;
//import inet.queueing.queue.DropTailQueue;
//import Nodes._20_Satellite.DSL._10_Physical.Sat_Dsl_Phy_LoRaRadio;
//import Nodes._10_Terminal._40_Application.Ter_App;
//
//           
//module Sat_Net_SatelliteRouting extends Sat_Net_SatelliteRouting
//{
//    parameters:
//        @class(satellite::SatelliteRouting);
//        @networkNode();
//        // *.interfaceTableModule = default(absPath(".interfaceTable"));
//        *.routingTableModule = default(routingTableType != "" ? absPath(".routingTable") : "");
//        *.energySourceModule = default(exists(energyStorage) ? absPath(".energyStorage") : "");
//		
//    submodules:
//        packetHandler: PacketHandlerRouting {
//            @display("p=700,100");
//        }
//
//        routing: <default("RoutingBase")> like IRoutingBase {
//            @display("p=500,300");
//        }
//        
//		queue: DropTailQueue {
//			@display("p=900,100");
//		}
//
//        packetDelayer[numGroundLinks+4]: TagBasedPacketDelayer {
//            //@display("p=900,300");
//        }
//
//        radio: Sat_Dsl_Phy_LoRaRadio{
//            @display("p=54,161");
//        }
//                                       
//	connections allowunconnected:
//        
//        // queueing
//        packetHandler.out --> queue.in;
//        queue.out --> packetHandler.in;

        // internal connections
//        packetHandler.leftIn <-- leftIn;
//        packetHandler.upIn <-- upIn;
//        packetHandler.rightIn <-- rightIn;
//        packetHandler.downIn <-- downIn;
//
//        packetHandler.leftOut --> packetDelayer[200].in;
//        packetDelayer[200].out --> leftIf.in;
//
//        packetHandler.upOut --> packetDelayer[201].in;
//        packetDelayer[201].out --> upIf.in;
//
//        packetHandler.rightOut --> packetDelayer[202].in;
//        packetDelayer[202].out --> rightIf.in;
//
//        packetHandler.downOut --> packetDelayer[203].in;
//        packetDelayer[203].out --> downIf.in;

//        for i=0..numGroundLinks-1 {
//            packetHandler.groundLinkIn[i] <-- groundLinkIn[i] ;
//            packetHandler.groundLinkOut[i] --> packetDelayer[i].in;                                  
//            packetDelayer[i].out --> glIf.in[i];
//        }
        
        ///packetHandler.groundLinkOut[i] --> packetDelayer[0].in;
                        
        // ACHF
        // LoRa packet to and from the LoRaGWNic and the PacketHandler
        // LoRaGWNic.upperLayerIn <-- packetHandler.lowerLayerGWLoRaOut;
        // LoRaGWNic.upperLayerOut --> packetHandler.lowerLayerGWLoRaIn;
        
        
        // This is the new
        //LoRaNic.upperLayerIn <-- packetHandler.lowerLayerLoRaOut;
        //LoRaNic.upperLayerOut --> packetHandler.lowerLayerLoRaIn;

        //SimpleLoRaApp.appOut --> LoRaNic.upperLayerIn;
        //LoRaNic.upperLayerOut --> SimpleLoRaApp.appIn;
        
        //packetHandler.lowerLayerLoRaOut --> SimpleLoRaApp.appIn;
        
        //LoRaNic.upperLayerIn <-- packetHandler.lowerLayerLoRaOut;
    
// }