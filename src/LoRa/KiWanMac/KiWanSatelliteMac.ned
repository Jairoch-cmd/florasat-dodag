package flora.LoRa.KiWanMac;

import inet.linklayer.base.MacProtocolBase;
import inet.linklayer.contract.IMacProtocol;

module KiWanSatelliteMac extends MacProtocolBase like IMacProtocol
{
    parameters:
        @class(KiWanSatelliteMac);
         // Setup
        string radioModule = default("^.radio"); // The path to the Radio module  //FIXME remove default value
        string address @mutable = default("auto"); 
        string queueModule = default(""); // name of optional external queue module
        int maxQueueSize = default(-1); // maximum queue length in frames; only used if queueModule==""
        int headerLength @unit(B) = default(8B);
        int mtu = default(1500);
        int satIndex = default(0);

        // LoRa parameters
        int LoRaSF = default(10);
        double LoRaTP = default(25);
        double LoRaCF= default(868000000);
        int LoRaBW = default(125000);
        int LoRaCR = default(1);
        
    gates:
        input upperMgmtIn;
        output upperMgmtOut;
        inout left;
        inout right;
        inout up;
        inout down;
    
    connections allowunconnected:
}
