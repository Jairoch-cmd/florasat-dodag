package Nodes._20_Satellite.GSL._10_Physical;

import inet.queueing.queue.DropTailQueue;
import Nodes._20_Satellite.ISL._10_Physical.ISLInterface;

module GLQueueInterface
{
    parameters:
        int numGroundLinks = default(40);
    gates:
        input in[numGroundLinks];
        output out[numGroundLinks];

    submodules:
        queue[numGroundLinks]: DropTailQueue {
            @display("p=900,100");
        }
        islIf[numGroundLinks]: ISLInterface;
        
    connections allowunconnected:
        for i=0..numGroundLinks-1 {
            in[i] --> queue[i].in;
            queue[i].out --> islIf[i].in;
            islIf[i].islOut --> out[i];
        }

}
