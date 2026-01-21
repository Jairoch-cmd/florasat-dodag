package Nodes._20_Satellite.DSL._10_Physical;

import Global.Utilities.LayerForwarder;
import Nodes._20_Satellite.DSL._10_Physical.Sat_Dsl_Phy_CustomRadio;

module Sat_Dsl_Phy extends LayerForwarder
{
    parameters:
        layerName = default("Sat_Dsl_Phy");
        @display("i=block/tunnel");

    submodules:
        radio: Sat_Dsl_Phy_CustomRadio {
            @display("p=100,100;i=device/antenna");
        }

    connections allowunconnected:
        upperIn --> radio.upperLayerIn;
        radio.upperLayerOut --> upperOut;
}
