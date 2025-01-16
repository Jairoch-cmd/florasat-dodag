import inet.common.TagBase;

namespace flora::satellite;

class QueueInsertionTimeTag extends inet::TagBase
{
    simtime_t insertionTime = inet::simTime();
}
