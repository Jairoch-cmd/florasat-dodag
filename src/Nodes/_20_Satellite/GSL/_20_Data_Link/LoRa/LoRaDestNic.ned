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


module LoRaDestNic extends WirelessInterface
{
    parameters:
        @display("i=block/ifcard");
        *.interfaceTableModule = default(absPath(this.interfaceTableModule));
        radio.typename = default("Nodes._20_Satellite.GSL._10_Physical.LoRa.Gateway.LoRaGWRadio");
        /// ACHF radio.antenna.mobilityModule = "^.^.^.mobility";
        radio.antenna.mobilityModule = "^.^.^.mobility";
        radio.transmitter.typename = "Nodes._shared._10_Physical.LoRa.transceiver.LoRaTransmitter";
        radio.transmitter.headerLength = 0B;
        radio.receiver.typename = "Nodes._shared._10_Physical.LoRa.transceiver.LoRaReceiver";
        radio.radioMediumModule = "^.^.^.LoRaMedium";
        mac.typename = default("Nodes._20_Satellite.GSL._20_Data_Link.LoRa.Mac.LoRaGWMac");
}
