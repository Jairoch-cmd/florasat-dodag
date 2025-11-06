// It's only a simple network layer for terminal nodes 
// that forwards packets to upper and lower layers.

package Nodes._10_Terminal._30_Network;

import Global.Utilities.LayerForwarder;

simple Ter_Net extends LayerForwarder
{
    parameters:
        layerName = default("Ter_Net");
        @display("i=block/network");
}
