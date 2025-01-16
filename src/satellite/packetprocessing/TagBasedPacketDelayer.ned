package flora.satellite.packetprocessing;

import inet.queueing.common.PacketDelayer;

simple TagBasedPacketDelayer extends PacketDelayer
{
    parameters:
        delay = 0s; // not used
        @class(satellite::packetprocessing::TagBasedPacketDelayer);
}