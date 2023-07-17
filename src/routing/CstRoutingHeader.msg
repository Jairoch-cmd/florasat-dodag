import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;

cplusplus {{
using namespace inet;
}}

namespace flora::routing;

class CstRoutingHeader extends inet::FieldsChunk {
    int srcGs;
    int dstGs;
}