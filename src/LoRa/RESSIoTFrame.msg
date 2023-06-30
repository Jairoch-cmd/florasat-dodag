//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

import inet.common.INETDefs;
import inet.common.Units;
import inet.common.packet.chunk.Chunk;
import inet.linklayer.common.MacAddress;

namespace flora;

cplusplus {{
	using namespace inet;
}}

class RESSIoTFrame extends inet::FieldsChunk {
    inet::MacAddress transmitterAddress;
	inet::MacAddress receiverAddress;
	
	int pktKind @enum(FrameType);
	
	inet::MacAddress CTSAddresses[];
	
	double length;
	simtime_t backOffTime;
	
	int numRTS = 0;
	
	simtime_t frameDuration;
	
	double LoRaTP;
    inet::Hz LoRaCF;
    int LoRaSF;
    inet::Hz LoRaBW;
    int LoRaCR;
    bool LoRaUseHeader;
}

enum FrameType {
    BEACONN = 0;
    RTS = 1;
    VCTS = 2;
    DATAA = 3;
}
