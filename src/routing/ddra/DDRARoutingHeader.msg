import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;

cplusplus {{
using namespace inet;
}}

namespace flora::routing::ddra;

enum PacketType {
    NORMAL = 0;
    CONGESTED = 1;
    FAILURE = 2;
};

class DDRARoutingHeader extends inet::FieldsChunk {
    int srcSat;
    int dstGs;
    int TTL;
    PacketType type;
    int failureTarget = -1;
}