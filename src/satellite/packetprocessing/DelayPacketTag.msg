import inet.common.TagBase;

namespace flora::satellite::packetprocessing;

class DelayPacketTag extends inet::TagBase
{
    simtime_t delay;
}