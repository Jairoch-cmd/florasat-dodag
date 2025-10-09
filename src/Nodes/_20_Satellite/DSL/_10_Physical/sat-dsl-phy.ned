package Nodes._20_Satellite.DSL._10_Physical;

import Global.Utilities.LayerForwarder;

simple SatellitePhysicalLayer_DSL extends LayerForwarder
{
    parameters:
        layerName = default("SatellitePhysicalLayerDSL");
        @display("i=block/tunnel");
}
