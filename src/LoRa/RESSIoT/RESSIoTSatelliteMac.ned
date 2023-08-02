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

package flora.LoRa.RESSIoT;

import inet.linklayer.base.MacProtocolBase;
import inet.linklayer.contract.IMacProtocol;


module RESSIoTSatelliteMac extends MacProtocolBase like IMacProtocol
{
    parameters:
        @class(RESSIoTSatelliteMac);
        
        // Protocol specific
        double propDelayGuard = default(0.005);
        
        int dataPacketLenBits = 504;
        int beaconPacketLenBits = 24;
        int vctsPacketLenBits = 88;
        
        double wrx = default(9);
        double wrxGuard = default(0.40); // Allows time for nodes to switch their radios to receiving before VCTS frame is broadcast
        
	    double drxGuard = default(0.40); // Allows time for nodes to switch their radios to receiving before Beacon frame is broadcast
        
        string radioModule = default("^.radio"); // The path to the Radio module  //FIXME remove default value
        string address @mutable = default("auto"); 
        
        string queueModule = default(""); // name of optional external queue module
        int maxQueueSize = default(-1); // maximum queue length in frames; only used if queueModule==""

        int headerLength @unit(B) = default(8B);
        
        int mtu = default(1500);
        
        int satIndex = default(0);
        
        // lora parameters
        int LoRaSF = default(10);
        double LoRaTP = default(25);
        double LoRaCF= default(868000000);
        int LoRaBW = default(125000);
        int LoRaCR = default(1);
            	
    	// Statistics
    	@signal[drxTimes](type="double");
    	@statistic[drxTimes](source="drxTimes"; record=vector; interpolationmode=none);
    	
    	@signal[vctsSizes](type="int");
    	@statistic[vctsSizes](source="vctsSizes"; record=vector; interpolationmode=none);
        
    gates:
        input upperMgmtIn;
        output upperMgmtOut;
        inout left;
        inout right;
        inout up;
        inout down;
    
    connections allowunconnected:
}
