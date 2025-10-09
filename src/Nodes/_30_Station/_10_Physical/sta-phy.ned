package Nodes._30_Station._10_Physical;

import Global.Utilities.LayerForwarder;

simple StationPhysicalLayer extends LayerForwarder
{
    parameters:
        layerName = default("StationPhysicalLayer");
        @display("i=block/tunnel");
}
