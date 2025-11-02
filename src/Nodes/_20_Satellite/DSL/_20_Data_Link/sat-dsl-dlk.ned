package Nodes._20_Satellite.DSL._20_Data_Link;

import Global.Utilities.LayerForwarder;

simple SatelliteDataLinkLayer_DSL extends LayerForwarder
{
    parameters:
        layerName = default("SatelliteDataLinkLayerDSL");
        @display("i=block/layer");
        @class(SatelliteDataLinkLayer_DSL);

}
	