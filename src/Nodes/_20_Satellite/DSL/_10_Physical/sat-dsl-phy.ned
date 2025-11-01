package Nodes._20_Satellite.DSL._10_Physical;

import Global.Utilities.LayerForwarder;

import Nodes._20_Satellite.DSL._10_Physical.Sat_Dsl_Phy_LoRaRadio;

module SatellitePhysicalLayer_DSL extends LayerForwarder
{
    parameters:
        layerName = default("SatellitePhysicalLayerDSL");
        @display("i=block/tunnel");

    submodules:
        radio: Sat_Dsl_Phy_LoRaRadio {
            @display("p=100,100;i=device/antenna");
        }

    connections allowunconnected:
        upperIn --> radio.upperLayerIn;
        radio.upperLayerOut --> upperOut;
}
