package Nodes._10_Terminal._30_Network;

import Global.Utilities.LayerForwarder;

simple TerminalNetworkLayer extends LayerForwarder
{
    parameters:
        layerName = default("TerminalNetworkLayer");
        @display("i=block/network");
}
