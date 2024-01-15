// CraSatellitePacketHandler.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.networklayer.packethandlers.cra;

import florasat.networklayer.packethandlers.ISatellitePacketHandler;
import inet.networklayer.base.NetworkProtocolBase;
import inet.networklayer.contract.INetworkProtocol;

simple CraSatellitePacketHandler like ISatellitePacketHandler  {
    parameters:
        @display("i=block/fork");
        @class(CraSatellitePacketHandler);

        @signal[packetSentToUpper](type=cPacket);
        @signal[packetReceivedFromUpper](type=cPacket);
        @signal[packetSentToLower](type=cPacket);
        @signal[packetReceivedFromLower](type=cPacket);
        @signal[packetDropped](type=cPacket);
}