package Nodes._20_Satellite;

import Global.Utilities.LayerForwarder;

import Nodes._20_Satellite.DSL._10_Physical.SatellitePhysicalLayer_DSL;
import Nodes._20_Satellite.DSL._20_Data_Link.SatelliteDataLinkLayer_DSL;

import Nodes._20_Satellite.ISL._10_Physical.SatellitePhysicalLayer_ISL;
import Nodes._20_Satellite.ISL._20_Data_Link.SatelliteDataLinkLayer_ISL;

import Nodes._20_Satellite.GSL._10_Physical.SatellitePhysicalLayer_GSL;
import Nodes._20_Satellite.GSL._20_Data_Link.SatelliteDataLinkLayer_GSL;

import Nodes._20_Satellite._30_Network.SatelliteNetworkLayer;
import Nodes._20_Satellite._40_Application.SatelliteApplicationLayer;
import Nodes._20_Satellite._50_Energy.SatelliteEnergy;
import Nodes._20_Satellite._60_Mobility.Sat_Mob_SatelliteMobility;
import Nodes._20_Satellite._60_Mobility.Sat_Mob_NoradA;

module Satellite extends LayerForwarder
{
    parameters:
        //@display("i=device/satellite;bgb=455,375");
        //@networkNode();
        @display("p=695.185,549.115;i=satellit_blue");
        @class(satellite::Sat);
        layerName = default("Satellite");
        
        //*.interfaceTableModule = default(absPath(".interfaceTable"));
        //*.net.nic.interfaceTableModule = default(absPath("^.interfaceTable"));
        *.routingTableModule = default(routingTableType != "" ? absPath(".routingTable") : "");
        *.energySourceModule = default(exists(energyStorage) ? absPath(".energyStorage") : "");
        
		double upperLatitudeBound = default(70.0);
        double lowerLatitudeBound = default(-70.0);
	gates:
        // ISL gates
        input leftIn;
        output leftOut;
        input upIn;
        output upOut;
        input rightIn;
        output rightOut;
        input downIn;
        output downOut;

        input groundLinkIn[40];
        output groundLinkOut[40];
        
        
    submodules:
        phyDSL: SatellitePhysicalLayer_DSL {
            @display("p=100,260");
        }
        dlkDSL: SatelliteDataLinkLayer_DSL {
            @display("p=100,190");
        }

        phyISL: SatellitePhysicalLayer_ISL {
            @display("p=170,260");
        }
        dlkISL: SatelliteDataLinkLayer_ISL {
            @display("p=170,190");
        }

        phyGSL: SatellitePhysicalLayer_GSL {
            @display("p=240,260");
        }
        dlkGSL: SatelliteDataLinkLayer_GSL {
            @display("p=240,190");
        }

        net: SatelliteNetworkLayer {
            @display("p=170,120;is=s"); //is=n
        }
        app: SatelliteApplicationLayer {
            @display("p=170,50");
        }
        energy: SatelliteEnergy {
            @display("p=273,108");
        }
        mobility: Sat_Mob_SatelliteMobility {
            @display("p=306,41");
        }
        NoradModule: Sat_Mob_NoradA {
            @display("p=311,190");
        }
        
	
     	
     	       
    connections allowunconnected:
        dlkDSL.lowerOut --> phyDSL.upperIn;
        phyDSL.upperOut --> dlkDSL.lowerIn;

        dlkISL.lowerOut --> phyISL.upperIn;
        phyISL.upperOut --> dlkISL.lowerIn;

        dlkGSL.lowerOut --> phyGSL.upperIn;
        phyGSL.upperOut --> dlkGSL.lowerIn;

        net.lowerOutDSL --> dlkDSL.upperIn;
        dlkDSL.upperOut --> net.lowerInDSL;

        net.lowerOutISL --> dlkISL.upperIn;
        dlkISL.upperOut --> net.lowerInISL;

        net.lowerOutGSL --> dlkGSL.upperIn;
        dlkGSL.upperOut --> net.lowerInGSL;
        
        
        ///app.lowerOut --> net.upperIn;
        ///net.upperOut --> app.lowerIn;
}
