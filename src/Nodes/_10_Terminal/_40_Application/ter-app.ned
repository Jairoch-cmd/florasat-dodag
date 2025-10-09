package Nodes._10_Terminal._40_Application;

import Global.Utilities.LayerForwarder;

simple TerminalApplicationLayer extends LayerForwarder
{
    parameters:
        layerName = default("TerminalApplicationLayer");
        @display("i=block/app");
}
