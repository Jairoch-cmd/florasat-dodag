package florasat.simulations.dtnTutorial;

import florasat.orbit.constellation.ConstellationCreator;
import florasat.orbit.constellation.topologycontrol.ITopologyControl;
import florasat.orbit.common.MobilityOrchestrator;
import florasat.ground.station.GroundStation;
import florasat.routing.common.CstlRoutingTable;
import florasat.routing_old.dtn.contactplan.ContactPlan;

import inet.visualizer.common.IntegratedVisualizer;
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;



network DtnSim
{
    parameters:
        @display("bgb=2160,1080;bgi=background_earth,s");
        int nrOfGS = default(2);

    submodules:
        groundStation[nrOfGS]: GroundStation;

        configurator: Ipv4NetworkConfigurator {
            @display("p=125,100");
        } // network autoconfiguration
        
        contactPlan: ContactPlan {
        	@display("p=-128,373.375");
        }

        constellation_creator: ConstellationCreator {
            @display("p=125,250;i=block/broadcast");
        }

        topology_control: <default("DynamicTopologyControl")> like ITopologyControl {
            @display("p=125,700");
        }

        mobility_orchestrator: MobilityOrchestrator {
            @display("p=125,550");
        }
        
        cstl_routing_table: CstlRoutingTable {
            @display("p=125,400");
        }

        visualizer: IntegratedVisualizer {
            @display("p=-128,875.0");
        }

    connections allowunconnected:
}
