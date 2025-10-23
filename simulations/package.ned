package Florasat;

import Nodes._10_Terminal.Terminal;
import Nodes._20_Satellite.Satellite;
import Nodes._30_Station.Station;
import Nodes._40_Server.Server;
import Global.Constellation_Creator.ConstellationCreator;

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
        satellite[numSatellites]: Satellite{
        	@display("p=695.185,549.115;i=satellit_blue");
        } 
        //{
            //@display("p=400,100,row,180");
        //}
        
        //station[numStations]: Station {
        //    @display("p=600,400,row,200");
        //}
        //server: Server {
        //    @display("p=800,400");
        //}
    connections allowunconnected:
        //for i=0..numStations-1 {
        //    station[i].backhaulOut --> BKH --> server.accessIn;
        //    server.accessOut --> BKH --> station[i].backhaulIn;
        //}
               
}
