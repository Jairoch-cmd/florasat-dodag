// GroundPacketHandler.ned
// Author: Robin Ohs
// Version: 1.0

package flora.routing.packethandlers;

import inet.networklayer.base.NetworkProtocolBase;
import inet.networklayer.contract.INetworkProtocol;

simple GroundPacketHandler extends NetworkProtocolBase like INetworkProtocol {
    parameters:
        @display("i=block/fork");
        @class(GroundPacketHandler);

        interfaceTableModule = "";

        string crcMode @enum("declared", "computed") = default("declared");
        int timeToLive = default(32);
        int multicastTimeToLive = default(32);
}