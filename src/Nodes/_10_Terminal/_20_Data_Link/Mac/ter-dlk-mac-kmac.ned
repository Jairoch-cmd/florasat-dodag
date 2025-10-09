package Nodes._10_Terminal._20_Data_Link.Mac;

import Global.Utilities.LayerForwarder;

simple TerminalKMAC extends LayerForwarder
{
    parameters:
        layerName = default("TerminalKMAC");
        @display("i=block/layer");
}
