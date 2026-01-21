package Nodes._10_Terminal._10_Physical;

import Global.Utilities.LayerForwarder;
import Nodes._10_Terminal._10_Physical.Ter_Phy_CustomRadio;

module Ter_Phy extends LayerForwarder
{
    parameters:
        layerName = default("Ter_Phy");
        @display("i=block/tunnel");
        
    gates:
        input radioIn;
        output radioOut;

    submodules:
        radio: Ter_Phy_CustomRadio {
            @display("p=100,100;i=device/antenna");
        }

    connections allowunconnected:
        upperIn --> radio.upperLayerIn;
        radio.upperLayerOut --> upperOut;
}
