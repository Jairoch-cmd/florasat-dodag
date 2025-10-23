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

package Nodes._20_Satellite.GSL._20_Data_Link.LoRa;

import inet.linklayer.common.WirelessInterface;


module LoRaDestGsNic extends WirelessInterface
{
    parameters:
        @display("i=block/ifcard");
        *.interfaceTableModule = default(absPath(this.interfaceTableModule));
        radio.typename = default("Nodes._10_Terminal._10_Physical.LoRa.LoRaGWRadio");
        /// ACHF radio.antenna.mobilityModule = "^.^.^.mobility";
        radio.antenna.mobilityModule = "^.^.^.gsMobility";
        radio.transmitter.typename = "Nodes._10_Terminal._10_Physical.LoRaPhy.LoRaTransmitter";
        radio.transmitter.headerLength = 0B;
        radio.receiver.typename = "Nodes._10_Terminal._10_Physical.LoRaPhy.LoRaReceiver";
        radio.radioMediumModule = "^.^.^.LoRaMedium";
        mac.typename = default("Nodes._20_Satellite.GSL._20_Data_Link.LoRa.Mac.LoRaGWMac");
}
