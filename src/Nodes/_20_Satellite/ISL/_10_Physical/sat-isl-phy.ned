package Nodes._20_Satellite.ISL._10_Physical;

import Global.Utilities.LayerForwarder;

simple SatellitePhysicalLayer_ISL extends LayerForwarder
{
    parameters:
        layerName = default("SatellitePhysicalLayerISL");
        @display("i=block/tunnel");
}
