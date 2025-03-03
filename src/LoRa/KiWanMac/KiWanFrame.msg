import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;
import inet.linklayer.common.MacAddress;
import LoRa.MacFrameBase;

namespace flora;

cplusplus {{
using namespace inet;
}}

// Frame type definitions 
enum KiWanFrameType {
    UL_DATA = 0;      // Uplink data frame
};

class KiWanFrame extends MacFrameBase {    
    int kind @enum(KiWanFrameType);
    int id;
}