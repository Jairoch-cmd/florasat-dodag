// CraGroundPacketHandler.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.networklayer.packethandlers.dtn;

import florasat.networklayer.packethandlers.ISatellitePacketHandler;
import inet.queueing.sink.ActivePacketSink;

simple DtnSatellitePacketHandler like ISatellitePacketHandler
{
    parameters:
        @class(satellite::DtnSatellitePacketHandler);
        @display("i=block/app");
        double packetLoss = default(0.0);

    gates:        
        // ISL gates
        inout left1;
        inout right1;
        inout up1;
        inout down1;
       
        // GroundStation gates
        inout groundLink[40] @labels(GroundStationGate);
       	output dtnTransportOut;
       	input dtnTransportIn;
}