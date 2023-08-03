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
import LoRa.LoRaMacFrameBase;

namespace flora;

cplusplus {{
	using namespace inet;
}}

class DQFrame extends LoRaMacFrameBase {
	int kind @enum(FrameKind);
	
	int contentionSlots[3];
	
	double queuedAt;
}

enum FrameKind {
    DQ_ARS = 0;
    DQ_DATA = 1;
    DQ_FBP = 2;
}

enum SlotKind {
    DQ_EMPTY = 0;
    DQ_SUCCESS = 1;
    DQ_COLLISION = 2;
}