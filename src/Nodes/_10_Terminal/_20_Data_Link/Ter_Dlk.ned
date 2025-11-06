package Nodes._10_Terminal._20_Data_Link;

import Global.Utilities.LayerForwarder;
import Nodes._10_Terminal._20_Data_Link.KiWanNodeMac;
import inet.linklayer.common.WirelessInterface;


module Ter_Dlk extends WirelessInterface 
{
    parameters:
        @display("i=block/layer");
		mac.typename = default("KiWanNodeMac");
	gates:
        input upperIn @optional;
        output upperOut @optional;
        input lowerIn @optional;
        output lowerOut @optional;
        
        
    
}
