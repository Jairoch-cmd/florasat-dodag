import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;

cplusplus {{
using namespace inet;
}}

namespace flora::routing::dspr;

class DSPRRoutingHeader extends inet::FieldsChunk {
    int dstGs = -1;
    int hop = 0;
    int route[];
}