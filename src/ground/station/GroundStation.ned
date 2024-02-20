// GroundStation.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.ground.station;

import florasat.core.mobility.ground.GroundStationMobility;
import florasat.core.communication.dynamicgate.DynamicGate;
import florasat.networklayer.packethandlers.cra.CraGroundPacketHandler;
import florasat.networklayer.IRoutingBase;

import inet.applications.contract.IApp;
import inet.common.MessageDispatcher;
import inet.transportlayer.contract.ITcp;
import inet.networklayer.contract.INetworkLayer;
import inet.networklayer.contract.INetworkLayer;
import inet.networklayer.common.InterfaceTable;
import inet.protocolelement.measurement.IMeasurementLayer;

module GroundStation
{
    parameters:
        @networkNode;
        @class(GroundStation);
        @display("i=device/receiverdish");

        string groundstation_name;
        double latitude_deg;
        double longitude_deg;
        double altitude_km;
        int num_apps = default(1);

        double switchingTime @unit(s);
        int packetCapacity;

        @figure[applicationLayer](type=rectangle; pos=250,5; size=1000,137; lineColor=#808080; cornerRadius=5; fillColor=#ffff00; fillOpacity=0.1);
        @figure[applicationLayer.title](type=text; pos=1245,10; anchor=ne; text="application layer");
        @figure[transportLayer](type=rectangle; pos=250,158; size=1000,134; fillColor=#ff0000; lineColor=#808080; cornerRadius=5; fillOpacity=0.1);
        @figure[transportLayer.title](type=text; pos=1245,163; anchor=ne; text="transport layer");
        @figure[networkLayer](type=rectangle; pos=250,308; size=1000,134; fillColor=#00ff00; lineColor=#808080; cornerRadius=5; fillOpacity=0.1);
        @figure[networkLayer.title](type=text; pos=1245,313; anchor=ne; text="network layer");
        @figure[linkLayer](type=rectangle; pos=250,458; size=1000,284; fillColor=#0000ff; lineColor=#808080; cornerRadius=5; fillOpacity=0.1);
        @figure[linkLayer.title](type=text; pos=1245,463; anchor=ne; text="link layer");
        @figure[interfaceLayer](type=rectangle; pos=250,758; size=1000,360; fillColor=#00ffff; lineColor=#808080; cornerRadius=5; fillOpacity=0.1);
        @figure[interfaceLayer.title](type=text; pos=1245,763; anchor=ne; text="interface layer");

    submodules:
        groundstation_mobility: GroundStationMobility {
            @display("p=102,310");
        }
        routing: <default("RoutingBase")> like IRoutingBase {
            @display("p=102,410");
        }
        satellite_link: DynamicGate {
            name = "GSL";
            @display("p=102,510");
            switchingTime = parent.switchingTime;
            packetCapacity = parent.packetCapacity;
        }
        ground_packet_handler: CraGroundPacketHandler  {
            @display("p=375,375;q=queue");
        }
        app[num_apps]: <> like IApp {
            @display("p=375,75,row,150");
        }
        at: MessageDispatcher {
            @display("p=750,150;b=1000,5,,,,1");
        }

        tcp: <default("Tcp")> like ITcp {
            @display("p=525,225");
        }
        
        measurementLayer: <default("")> like IMeasurementLayer {
            @display("p=650,225");
        }

        tn: MessageDispatcher {
            @display("p=750,300;b=1000,5,,,,1");
        }

    connections allowunconnected:
        for i=0..num_apps-1 {
            app[i].socketOut --> at.in++;
            app[i].socketIn <-- at.out++;
        }

        at.out++ --> tcp.appIn;
        at.in++ <-- tcp.appOut;

        tcp.ipOut --> { @reconnect; } --> measurementLayer.upperLayerIn;
        measurementLayer.lowerLayerOut --> { @reconnect; } --> tn.in++;
        tcp.ipIn <-- { @reconnect; } <-- measurementLayer.upperLayerOut;
        measurementLayer.lowerLayerIn <-- { @reconnect; } <-- tn.out++;

        tn.out++ --> ground_packet_handler.transportIn;
        tn.in++ <-- ground_packet_handler.transportOut;
}
