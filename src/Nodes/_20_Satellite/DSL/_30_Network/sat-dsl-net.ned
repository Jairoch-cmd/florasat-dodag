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

package Nodes._20_Satellite.DSL._30_Network;

import Global.Utilities.LayerForwarder;

module SatelliteNetworkLayer_DSL extends LayerForwarder
{
    parameters:
        layerName = default("SatelliteNetworkLayerDSL");
        @display("i=block/tunnel");
	gates:
        // LoRa gates
        input lowerLayerLoRaIn @labels(LoRaGate/up);
        output lowerLayerLoRaOut @labels(LoRaGate/down);
                
        input lowerLayerGWLoRaIn @labels(LoRaGate/up);
        output lowerLayerGWLoRaOut @labels(LoRaGate/down);
        
            
}