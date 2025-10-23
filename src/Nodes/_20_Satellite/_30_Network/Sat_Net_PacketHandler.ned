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

package Nodes._20_Satellite._30_Network;

import inet.queueing.base.PacketSinkBase;
import inet.queueing.contract.IActivePacketSink;

simple Sat_Net_Packet extends PacketSinkBase like IActivePacketSink {
    parameters: 
        
        displayStringTextFormat = default("processed %p pk (%l)\ndropped %d pk");
        /////////@class(satellite::PacketHandlerRouting);
        @display("i=block/app");
        int numGroundLinks = default(40);
		
		@signal[LoRa_GWPacketReceived](type=long); // optional
        @statistic[LoRa_GWPacketReceived](source=LoRa_GWPacketReceived; record=count);
        
        @signal[packetSent](type=inet::Packet);
        @signal[packetReceived](type=inet::Packet);
        @signal[controlPacketSent](type=inet::Packet);
        @signal[controlPacketReceived](type=inet::Packet);
        @signal[controlPacketReceived](type=inet::Packet);

        volatile double processingDelay @unit(s);
        volatile double ackDelay @unit(s);		
	
	gates: 
	    input in @labels(pull);
	    output out;
	    
}