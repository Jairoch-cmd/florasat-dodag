// QueueInterface.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.core.communication.dynamicgate;

import inet.queueing.queue.DropTailQueue;
import inet.queueing.server.PacketServer;

import florasat.core.communication.dynamicgate.Interface;

module QueueInterface
{
    parameters:
        double switchingTime @unit(s);
        int packetCapacity;

    gates:
        input in;
        output out;

    submodules:
        queue_server: DropTailQueue {
            packetCapacity = parent.packetCapacity;
        }
        queue_interface: DropTailQueue {
            packetCapacity = parent.packetCapacity;
        }
        server: PacketServer {
            processingTime = parent.switchingTime;
        }
        intf: Interface;

    connections allowunconnected:
        in --> queue_server.in;
        queue_server.out --> server.in;
        server.out --> queue_interface.in;
        queue_interface.out --> intf.in;
        intf.ifOut --> out;
}

