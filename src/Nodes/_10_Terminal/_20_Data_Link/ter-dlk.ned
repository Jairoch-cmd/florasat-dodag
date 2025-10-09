package Nodes._10_Terminal._20_Data_Link;

import Global.Utilities.LayerForwarder;

simple TerminalDataLinkLayer extends LayerForwarder
{
    parameters:
        layerName = default("TerminalDataLinkLayer");
        @display("i=block/datalink");
}
