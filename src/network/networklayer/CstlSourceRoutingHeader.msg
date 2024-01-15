import inet.common.packet.chunk.Chunk;

namespace florasat;

class CstlSourceRoutingHeader extends inet::FieldsChunk {
    uint8_t srcGs;
    uint8_t dstGs;
    uint16_t satellite[]; 
}