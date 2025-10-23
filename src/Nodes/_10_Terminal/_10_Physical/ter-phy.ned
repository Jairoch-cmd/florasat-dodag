package Nodes._10_Terminal._10_Physical;

import Global.Utilities.LayerForwarder;

import Nodes._10_Terminal._10_Physical.LoRa.LoRaRadio;

module TerminalPhysicalLayer extends LayerForwarder
{
    parameters:
        layerName = default("TerminalPhysicalLayer");
        @display("i=block/tunnel");
        
    submodules:
        radio: Nodes._10_Terminal._10_Physical.LoRa.LoRaRadio {
            @display("p=100,100;i=device/antenna");
        }
}
