// CraGroundPacketHandler.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.networklayer.packethandlers.cra;

import florasat.networklayer.packethandlers.IGroundPacketHandler;
import inet.networklayer.base.NetworkProtocolBase;
import inet.networklayer.contract.INetworkProtocol;

simple CraGroundPacketHandler extends NetworkProtocolBase like INetworkProtocol {
    parameters:
        @display("i=block/fork");
        @class(CraGroundPacketHandler);

        interfaceTableModule = "";

        string crcMode @enum("declared", "computed") = default("declared");
        int timeToLive = default(32);
        int multicastTimeToLive = default(32);
}