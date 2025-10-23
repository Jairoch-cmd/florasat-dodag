package Nodes._20_Satellite.ISL._20_Data_Link;

import Global.Utilities.LayerForwarder;

simple SatelliteDataLinkLayer_ISL extends LayerForwarder
{
    parameters:
        layerName = default("SatelliteDataLinkLayerISL");
        @display("i=block/layer");
}
	