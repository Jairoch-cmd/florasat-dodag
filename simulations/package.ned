package Florasat;

import Nodes._10_Terminal.Terminal;
import Nodes._20_Satellite.Satellite;
import Nodes._30_Station.Station;
import Nodes._40_Server.Server;

channel BKH extends ned.DatarateChannel
{
    datarate = 1Gbps;
    delay = 0s;
    @display("ls=gray,2");
}

network Florasat
{
    parameters:
        int numTerminals = default(4);
        int numSatellites = default(1);
        int numStations = default(1);
        @display("bgb=900,600");
    submodules:
        terminal[numTerminals]: Terminal {
            @display("p=120,400,row,120");
        }
        satellite[numSatellites]: Satellite {
            @display("p=400,100,row,180");
        }
        station[numStations]: Station {
            @display("p=600,400,row,200");
        }
        server: Server {
            @display("p=800,400");
        }
    connections allowunconnected:
        for i=0..numStations-1 {
            station[i].backhaulOut --> BKH --> server.accessIn;
            server.accessOut --> BKH --> station[i].backhaulIn;
        }
}
