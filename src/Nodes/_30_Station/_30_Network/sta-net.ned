package Nodes._30_Station._30_Network;

import Global.Utilities.LayerForwarder;

simple StationNetworkLayer extends LayerForwarder
{
    parameters:
        layerName = default("StationNetworkLayer");
        @display("i=block/network");
}
