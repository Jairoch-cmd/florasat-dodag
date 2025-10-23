package Nodes._30_Station._20_Data_Link;

import Global.Utilities.LayerForwarder;

simple StationDataLinkLayer extends LayerForwarder
{
    parameters:
        layerName = default("StationDataLinkLayer");
        @display("i=block/layer");
}
