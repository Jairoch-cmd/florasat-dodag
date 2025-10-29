package Florasat;

import Nodes._10_Terminal.Terminal;
import Nodes._20_Satellite.Satellite;
import Nodes._30_Station.Station;
import Nodes._40_Server.Server;
import Global.Constellation_Creator.ConstellationCreator;
import Global.Topology_Control.TopologyControlBase;
import Global.Topology_Control.ConstellationTopologyControl;
import inet.visualizer.common.IntegratedVisualizer;
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;
import inet.physicallayer.wireless.unitdisk.UnitDiskRadioMedium;

import Nodes._20_Satellite._60_Mobility.Sat_Mob_Orchestrator;

channel BKH extends ned.DatarateChannel
{
    datarate = 1Gbps;
    delay = 0s;
    @display("ls=gray,2");
}

network Florasat
{
    parameters:
        @display("bgb=2160,1080;bgi=background_earth,s");
        int numTerminals = default(30);
        int numSatellites = default(16);
        int numStations = default(1);
        
    submodules:
        terminal[numTerminals]: Terminal; 
        //{
        //    @display("p=120,400,row,120");
        //}
        satellite[numSatellites]: Satellite;
        //{
        //	@display("p=695.185,549.115;i=satellit_blue");
        //}
        
		constellationCreator: ConstellationCreator {
            @display("p=25,473.375;i=block/cogwheel");
        } 
        //{
            //@display("p=400,100,row,180");
        //}
        
        station[numStations]: Station; 
        //{
        //    @display("p=600,400,row,200");
        //}
        //server: Server {
        //    @display("p=800,400");
        //}
        
        topologyControl: ConstellationTopologyControl {
            @display("p=25,573.375;i=block/network2");
        }
        
		visualizer: IntegratedVisualizer {
            @display("p=25,873.375");
        }
        
        configurator: Ipv4NetworkConfigurator {
            @display("p=25,273.375;i=block/routing");
        } // network autoconfiguration
        
        
       	satMobilityOrchestrator: Sat_Mob_Orchestrator {
            @display("p=25,673.375;i=block/rightarrow");
        }
		//dummyMedium: UnitDiskRadioMedium {
        //    @display("p=121.725,927.815;is=s");
        //}
        
    connections allowunconnected:
        //for i=0..numStations-1 {
        //    station[i].backhaulOut --> BKH --> server.accessIn;
        //    server.accessOut --> BKH --> station[i].backhaulIn;
        //}
               
}
