package Nodes._10_Terminal._20_Data_Link;

import Global.Utilities.LayerForwarder;
import Nodes._10_Terminal._20_Data_Link.Ter_Dlk_kMac;


module Ter_Dlk
{
    parameters:
        @display("i=block/layer");
        
    gates:
        input upperIn @optional;
        output upperOut @optional;
        input lowerIn @optional;
        output lowerOut @optional;
        
    submodules:
        mac: Ter_Dlk_kMac {
            @display("p=100,100");
        }
        
    connections allowunconnected:
        // Normal layer stack connection (from network layer)
        upperIn --> mac.upperLayerIn;
        mac.upperLayerOut --> upperOut;
        
        // Physical layer connections
        lowerIn --> mac.lowerLayerIn;
        mac.lowerLayerOut --> lowerOut;
}
