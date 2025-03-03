package flora.LoRa.KiWanMac;

import inet.linklayer.base.MacProtocolBase;
import inet.linklayer.contract.IMacProtocol;
import inet.queueing.contract.IPacketQueue;

module KiWanNodeMac extends MacProtocolBase like IMacProtocol
{
    parameters:
        @class(KiWanNodeMac);
        
        // Radio configuration
        string radioModule = default("^.radio");  // Path to radio module
        
        // MAC address for this device
        string address @mutable = default("auto");  // MAC address, 'auto' for auto-assigned
        
        // Network interface configuration
        int mtu = default(1500);  // Maximum Transmission Unit

        // Mac paramerters
        double ttwDuration = default(40);   // Duration of transmission window
        double ttwIdle = default(30);       // Idle time between transmission windows
        double ttxStart = default(0);       // Time to start transmission
        double ttxIdle = default(10);       // Idle time between transmissions

        int Ntw = default(3);               // Number of transmissions windows
        int Ntx = default(2);               // Number of transmissions per window

        int currentTwCount = default(3);    // Current transmission window count
        int currentTxCount = default(2);    // Current transmission count
        
        // lora parameters
        int LoRaSF = default(10);
        double LoRaTP = default(25);
        double LoRaCF = default(868000000);
        int LoRaBW = default(125000);
        int LoRaCR = default(1);
        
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
