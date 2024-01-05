import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;

namespace flora::routing::directed;

class DirectedRoutingHeader extends inet::FieldsChunk {
    int dstGs;
    int dstSat;
    int hop = 0;
    int route[];
}