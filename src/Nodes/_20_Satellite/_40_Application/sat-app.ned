package Nodes._20_Satellite._40_Application;

import Global.Utilities.LayerForwarder;

simple SatelliteApplicationLayer extends LayerForwarder
{
    parameters:
        layerName = default("SatelliteApplication");
        @display("i=block/app");
}
