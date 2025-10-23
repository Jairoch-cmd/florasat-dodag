package Nodes._20_Satellite.GSL._10_Physical;

import Global.Utilities.LayerForwarder;

//simple 
module SatellitePhysicalLayer_GSL extends LayerForwarder
{
    parameters:
        @networkNode();
        layerName = default("SatellitePhysicalLayerGSL");
        @display("i=block/tunnel");
        
        int numGroundLinks = default(40);
        
	gates:
		input groundLinkIn[numGroundLinks];
        output groundLinkOut[numGroundLinks];
        
	submodules: 
	    glIf: GLQueueInterface;
	
	connections allowunconnected:
        
}
