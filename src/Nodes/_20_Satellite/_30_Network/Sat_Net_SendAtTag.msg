import inet.common.TagBase;

namespace satellite;

class Sat_Net_SendAtTag extends inet::TagBase
{
    simtime_t sendAt = inet::simTime();
}
