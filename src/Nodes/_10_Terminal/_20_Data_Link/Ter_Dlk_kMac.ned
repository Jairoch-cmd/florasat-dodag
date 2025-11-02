package Nodes._10_Terminal._20_Data_Link;

import inet.linklayer.base.MacProtocolBase;
import inet.linklayer.contract.IMacProtocol;
import inet.queueing.contract.IPacketQueue;

module KiWanNodeMac extends MacProtocolBase like IMacProtocol
{
    parameters:
        @class(mac::Ter_Dlk_kMac);
        
        // Radio configuration
        string radioModule = default("^.^.phy.radio");        // Path to radio module
        string address @mutable = default("auto");      // MAC address, 'auto' for auto-assigned
        int mtu = default(1500);                        // Maximum Transmission Unit

        // Mac parameters
        double ttwDuration @unit(s) = default(900s);    // Duration of transmission window
        double ttwIdle @unit(s) = default(0s);          // Idle time between transmission windows
        double ttxStart_min @unit(s) = default(0s);     // Minimum time to start first transmission
        double ttxStart_max @unit(s) = default(60s);    // Maximum time to start first transmission
        double ttxIdle_min @unit(s) = default(90s);     // Minimum idle time between transmissions
        double ttxIdle_max @unit(s) = default(110s);    // Maximum idle time between transmissions

        int Ntw = default(1);                           // Number of transmission windows
        int Ntx = default(6);                           // Number of transmissions per window
        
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
