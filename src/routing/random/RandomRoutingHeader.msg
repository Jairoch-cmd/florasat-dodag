import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;

cplusplus {{
using namespace inet;
}}

namespace flora::routing;

class RandomRoutingHeader extends inet::FieldsChunk {
    int dstGs;
    int TTL;
}