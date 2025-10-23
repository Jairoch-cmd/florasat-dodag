package Nodes._10_Terminal._10_Physical;

import Global.Utilities.LayerForwarder;

simple TerminalPhysicalLayer extends LayerForwarder
{
    parameters:
        layerName = default("TerminalPhysicalLayer");
        @display("i=block/tunnel");
}
