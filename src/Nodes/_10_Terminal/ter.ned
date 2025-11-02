package Nodes._10_Terminal;

import Global.Utilities.LayerForwarder;

import Nodes._10_Terminal._10_Physical.TerminalPhysicalLayer;
import Nodes._10_Terminal._20_Data_Link.TerminalDataLinkLayer;
import Nodes._10_Terminal._30_Network.TerminalNetworkLayer;
import Nodes._10_Terminal._40_Application.Ter_App;
import Nodes._10_Terminal._50_Energy.TerminalEnergy;
import Nodes._10_Terminal._60_Mobility.Ter_Mob_UniformGroundMobility;
import Nodes._10_Terminal._20_Data_Link.KiWanNodeMac;

module Terminal extends LayerForwarder
{
    parameters:
        @networkNode();
        // *.interfaceTableModule = default(absPath(".interfaceTable"));
        @display("bgb=269.43335,304.14;i=device/accesspoint,gold,90;is=s");
        @class(terminal::Ter);
        layerName = default("Terminal");
        bool sendData @mutable = default(true);
        int dstGsOrDev = default(0);

    gates:
        input radioIn;
        output radioOut;
        
    submodules:
        phy: TerminalPhysicalLayer {
            @display("p=100,250");
        }
        dlk: TerminalDataLinkLayer {
            @display("p=100,180");
        }
        net: TerminalNetworkLayer {
            @display("p=100,110");
        }
        app: Ter_App {
            @display("p=100,40");
        }
        eng: TerminalEnergy {
            @display("p=240,160");
        }
        mob: Ter_Mob_UniformGroundMobility {
            @display("p=240,220");
        }
        
    connections allowunconnected:
        dlk.lowerOut --> phy.upperIn;
        phy.upperOut --> dlk.lowerIn;

        net.lowerOut --> dlk.upperIn;
        dlk.upperOut --> net.lowerIn;

        app.lowerOut --> net.upperIn;
        net.upperOut --> app.lowerIn;
        
        
        app.appOut --> dlk.upperLayerIn;// if sendData;
        dlk.upperLayerOut --> app.appIn;// if sendData;
        
}
