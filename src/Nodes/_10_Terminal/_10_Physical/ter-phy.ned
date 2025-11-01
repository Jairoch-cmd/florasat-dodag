package Nodes._10_Terminal._10_Physical;

import Global.Utilities.LayerForwarder;

import Nodes._10_Terminal._10_Physical.Ter_Phy_LoRaRadio;

module TerminalPhysicalLayer extends LayerForwarder
{
    parameters:
        layerName = default("TerminalPhysicalLayer");
        @display("i=block/tunnel");
        
    gates:
        input radioIn;
        output radioOut;

    submodules:
        radio: Ter_Phy_LoRaRadio {
            @display("p=100,100;i=device/antenna");
        }

    connections allowunconnected:
        upperIn --> radio.upperLayerIn;
        radio.upperLayerOut --> upperOut;
}
