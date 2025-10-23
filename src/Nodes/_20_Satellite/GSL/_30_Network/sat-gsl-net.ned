package Nodes._20_Satellite.GSL._30_Network;

import Global.Utilities.LayerForwarder;

module SatelliteNetworkLayer_GSL extends LayerForwarder
{
    parameters:
        layerName = default("SatelliteNetworkLayerGSL");
        @display("i=block/tunnel");        
		int numGroundLinks = default(40);
		
	gates:
        // GroundStation gates
		input groundLinkIn[numGroundLinks];        
        output groundLinkOut [numGroundLinks];
            
}
