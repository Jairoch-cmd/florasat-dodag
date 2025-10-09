package Nodes._10_Terminal;

import Global.Utilities.LayerForwarder;

import Nodes._10_Terminal._10_Physical.TerminalPhysicalLayer;
import Nodes._10_Terminal._20_Data_Link.TerminalDataLinkLayer;
import Nodes._10_Terminal._30_Network.TerminalNetworkLayer;
import Nodes._10_Terminal._40_Application.TerminalApplicationLayer;
import Nodes._10_Terminal._50_Energy.TerminalEnergy;
import Nodes._10_Terminal._60_Mobility.TerminalMobility;

module Terminal extends LayerForwarder
{
    parameters:
        @display("i=device/accesspoint");
    gates:
        input radioIn;
        output radioOut;
    submodules:
        phy: TerminalPhysicalLayer {
            @display("p=100,250");
        }
        dlk: TerminalDataLinkLayer {
            @display("p=100,180;i=block/layer");
        }
        net: TerminalNetworkLayer {
            @display("p=100,110");
        }
        app: TerminalApplicationLayer {
            @display("p=100,40");
        }
        eng: TerminalEnergy {
            @display("p=240,160");
        }
        mob: TerminalMobility {
            @display("p=240,220");
        }
    connections:
        dlk.lowerOut --> phy.upperIn;
        phy.upperOut --> dlk.lowerIn;

        net.lowerOut --> dlk.upperIn;
        dlk.upperOut --> net.lowerIn;

        app.lowerOut --> net.upperIn;
        net.upperOut --> app.lowerIn;
}
