package Nodes._20_Satellite.ISL._30_Network;

import Global.Utilities.LayerForwarder;

module SatelliteNetworkLayer_ISL extends LayerForwarder
{
    parameters:
        layerName = default("SatelliteNetworkLayerISL");
        @display("i=block/tunnel");      
                	
	gates:
		// ISL gates
        input leftIn;
        output leftOut;
        input upIn;
        output upOut;
        input rightIn;
        output rightOut;
        input downIn;
        output downOut;    
            
}
