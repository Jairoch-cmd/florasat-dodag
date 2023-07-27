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

package flora.LoRa.DQ;

import inet.linklayer.base.MacProtocolBase;
import inet.linklayer.contract.IMacProtocol;
import inet.queueing.contract.IPacketQueue;

module DQNodeMac extends MacProtocolBase like IMacProtocol
{
    parameters:
        @class(DQNodeMac);
        
        // Protocol specific
        string distribution = default("uniform");
        
        int numContentionSlots = default(3);
        
	    int arsPacketLengthBits = default(1500);
        double arsPropDelayGuard = default(0.25);
        
	    int dataPacketLengthBits = default(1500);
        double dataPropDelayGuard = default(0.25);
        
        double ifsGuard = default(0.25);
        
	    int fbpPacketLengthBits = default(1500);
        double fbpPropDelayGuard = default(0.25);
        
        // LoRa parameters
        int LoRaSF = default(10);
        
        // Setup
        string radioModule = default("^.radio"); // The path to the Radio module  //FIXME remove default value
        string address @mutable = default("auto"); 
        int headerLength @unit(B) = default(8B);
    	int mtu = default(1500);
        
    gates:
        input upperMgmtIn;
        output upperMgmtOut;
        
    submodules:
        queue: <default("DropTailQueue")> like IPacketQueue {
            parameters:
                packetCapacity = default(-1);
                @display("p=100,100;q=l2queue");
        }
}
