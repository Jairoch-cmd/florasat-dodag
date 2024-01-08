// SatellitePacketHandler.ned
// Author: Robin Ohs
// Version: 1.0

package flora.routing.packethandlers;

import inet.networklayer.base.NetworkProtocolBase;
import inet.networklayer.contract.INetworkProtocol;

simple SatellitePacketHandler  {
    parameters:
        @display("i=block/fork");
        @class(SatellitePacketHandler);

        @signal[packetSentToUpper](type=cPacket);
        @signal[packetReceivedFromUpper](type=cPacket);
        @signal[packetSentToLower](type=cPacket);
        @signal[packetReceivedFromLower](type=cPacket);
        @signal[packetDropped](type=cPacket);
}