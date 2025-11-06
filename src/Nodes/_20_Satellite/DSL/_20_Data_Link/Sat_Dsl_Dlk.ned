package Nodes._20_Satellite.DSL._20_Data_Link;

import Global.Utilities.LayerForwarder;

simple Sat_Dsl_Dlk extends LayerForwarder
{
    parameters:
        layerName = default("Sat_Dsl_Dlk");
        @display("i=block/layer");
        @class(Sat_Dsl_Dlk);
}
	