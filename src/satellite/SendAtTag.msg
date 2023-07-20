import inet.common.TagBase;

namespace flora::satellite;

class SendAtTag extends inet::TagBase
{
    simtime_t sendAt = inet::simTime();
}
