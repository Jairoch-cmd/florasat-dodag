package Nodes._30_Station;

import Global.Utilities.LayerForwarder;

import Nodes._30_Station._10_Physical.StationPhysicalLayer;
import Nodes._30_Station._20_Data_Link.StationDataLinkLayer;
import Nodes._30_Station._30_Network.Sta_Net;
import Nodes._30_Station._40_Application.StationApplicationLayer;
import Nodes._30_Station._50_Energy.StationEnergy;
import Nodes._30_Station._60_Mobility.Sta_Mob_StationMobility;

module Station extends LayerForwarder
{
	parameters:
		@display("i=device/receiverdish");
		@class(station::Sta);
		layerName = default("Station");
		
		bool sendData @mutable = default(false);
        int dstGsOrDev = default(1);
	gates:
		input backhaulIn;
		output backhaulOut;
		
		inout ethg @labels(EtherFrame-conn) @allowUnconnected;
        inout satelliteLink[40] @labels(EtherFrame-conn);
	submodules:
		phy: StationPhysicalLayer {
			@display("p=100,260");
		}
		dlk: StationDataLinkLayer {
			@display("p=100,190");
		}
		net: Sta_Net {
			@display("p=100,120");
		}
		app: StationApplicationLayer {
			@display("p=100,50");
		}
		energy: StationEnergy {
			@display("p=230,170");
		}
		mobility: Sta_Mob_StationMobility {
			@display("p=230,230");
		}
	connections allowunconnected:
		app.lowerOut --> net.upperIn;
		net.upperOut --> app.lowerIn;

		net.lowerOut --> dlk.upperIn;
		dlk.upperOut --> net.lowerIn;

		dlk.lowerOut --> phy.upperIn;
		phy.upperOut --> dlk.lowerIn;

		backhaulIn --> phy.lowerIn;
		phy.lowerOut --> backhaulOut;
}
