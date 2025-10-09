package Nodes._20_Satellite._30_Network;

import Global.Utilities.LayerForwarder;

simple SatelliteNetworkLayer extends LayerForwarder
{
    parameters:
        layerName = default("SatelliteNetwork");
        @display("i=block/network");
    gates:
        input lowerInDSL;
        output lowerOutDSL;
        input lowerInISL;
        output lowerOutISL;
        input lowerInGSL;
        output lowerOutGSL;
}
