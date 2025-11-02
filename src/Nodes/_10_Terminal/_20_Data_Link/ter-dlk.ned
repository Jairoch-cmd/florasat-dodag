package Nodes._10_Terminal._20_Data_Link;

import Global.Utilities.LayerForwarder;
import Nodes._10_Terminal._20_Data_Link.KiWanNodeMac;
import inet.linklayer.common.WirelessInterface;
//import inet.linklayer.common.NetworkInterface;
//import inet.networklayer.common.NetworkInterface;

module TerminalDataLinkLayer extends WirelessInterface // LayerForwarder
{
    parameters:
        //layerName = default("TerminalDataLinkLayer");
        @display("i=block/layer");
		mac.typename = default("KiWanNodeMac");
    	
    	//*.radioModule = default("^.^.phy.radio");    	
    	/////radio.typename = default(""); //Ter_Phy_LoRaRadio
        
        *.interfaceTableModule = default(absPath(this.interfaceTableModule));
        /////radio.antenna.mobilityModule = "^.^.^.mob"; //default(this.antennaMobilityModule);    
        /////radio.transmitter.typename = "LoRaTransmitter";
        /////radio.transmitter.headerLength = 0B;
        /////radio.receiver.typename = "LoRaReceiver";
        //mac.typename = default("LoRaMac");
        
	gates:
        input upperIn @optional;
        output upperOut @optional;
        input lowerIn @optional;
        output lowerOut @optional;
        
        
    
}
