import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;

cplusplus {{
using namespace inet;
}}

namespace flora::routing::disco;

class DiscoHeader extends inet::FieldsChunk {
    int dstGs = 0;
    int hop = 0;
    int route[];
}