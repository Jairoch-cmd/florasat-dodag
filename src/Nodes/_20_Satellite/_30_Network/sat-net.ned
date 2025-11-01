package Nodes._20_Satellite._30_Network;

import Global.Utilities.LayerForwarder;
//import inet.linklayer.lorawan.LoRaNic;
//import inet.linklayer.common.WirelessInterface;
//import inet.networklayer.common.InterfaceTable;

module SatelliteNetworkLayer extends LayerForwarder
{
    parameters:
        @networkNode();
        layerName = default("SatelliteNetwork");
        
        // *.interfaceTableModule = default(absPath("^.interfaceTable"));
        @display("i=block/network");
        
        int numGroundLinks = default(40);
    gates:
        
        // ISL gates
        input leftIn;
        output leftOut;
        input upIn;
        output upOut;
        input rightIn;
        output rightOut;
        input downIn;
        output downOut;  
        
       
        // GroundStation gates
        input groundLinkIn[numGroundLinks];        
        output groundLinkOut [numGroundLinks];
        
		// LoRa gates
        input lowerLayerLoRaIn @labels(LoRaGate/up);
        output lowerLayerLoRaOut @labels(LoRaGate/down);
                
        input lowerLayerGWLoRaIn @labels(LoRaGate/up);
        output lowerLayerGWLoRaOut @labels(LoRaGate/down);

	
		input lowerInDSL;
        output lowerOutDSL;
        input lowerInISL;
        output lowerOutISL;
        input lowerInGSL;
        output lowerOutGSL;
		
	submodules:	    

}
