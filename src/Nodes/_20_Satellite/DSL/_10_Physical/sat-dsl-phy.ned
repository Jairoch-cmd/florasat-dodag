package Nodes._20_Satellite.DSL._10_Physical;

import Global.Utilities.LayerForwarder;

import Nodes._20_Satellite.DSL._10_Physical.LoRa.LoRaGWRadio;

module SatellitePhysicalLayer_DSL extends LayerForwarder
{
    parameters:
        layerName = default("SatellitePhysicalLayerDSL");
        @display("i=block/tunnel");

    submodules:
        radio: LoRaGWRadio {
            @display("p=100,100;i=device/antenna");
        }
}
