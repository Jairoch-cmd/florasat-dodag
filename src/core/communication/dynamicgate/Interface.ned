// Interface.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.core.communication.dynamicgate;

import inet.queueing.base.PacketSinkBase;
import inet.queueing.contract.IActivePacketSink;

simple Interface extends PacketSinkBase like IActivePacketSink
{
    parameters:
        @class(Interface);
        displayStringTextFormat = default("processed %p pk (%l) dropped %d");
        @display("i=block/app");

        @signal[packetSent](type=inet::Packet);
        @signal[packetReceived](type=inet::Packet);

    gates:
        input ifIn;
        output ifOut;

        input in @labels(pull);
        output out;
}

