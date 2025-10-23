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

package Nodes._10_Terminal._20_Data_Link.LoRa;

import inet.linklayer.common.WirelessInterface;

module LoRaNic extends WirelessInterface 
{    
    parameters:
        string antennaMobilityModule = default("^.^.^.mobility"); // configurable via .ini
    
    @display("i=block/ifcard");    
    *.interfaceTableModule = default(absPath(this.interfaceTableModule));
        radio.typename = default("Nodes._10_Terminal._10_Physical.LoRa.Terminal.LoRaRadio");
        radio.antenna.mobilityModule = default(this.antennaMobilityModule);    
        radio.transmitter.typename = "Nodes._shared._10_Physical.LoRa.transceiver.LoRaTransmitter";
        radio.transmitter.headerLength = 0B;
        radio.receiver.typename = "Nodes._shared._10_Physical.LoRa.transceiver.LoRaReceiver";
        mac.typename = default("Nodes._10_Terminal._20_Data_Link.LoRa.Mac.LoRaMac");
}
