package florasat.simulations.routing;

import florasat.orbit.constellation.ConstellationCreator;
import florasat.orbit.constellation.topologycontrol.ITopologyControl;
import florasat.orbit.common.MobilityOrchestrator;
import florasat.ground.station.GroundStation;
import florasat.networklayer.common.CstlRoutingTable;

import inet.visualizer.common.IntegratedVisualizer;
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;


@license(LGPL);
network Routing
{
    parameters:
        @display("bgb=2160,1080;bgi=background_earth,s");
        int num_groundstations;

    submodules:
        groundstation[num_groundstations]: GroundStation;

        configurator: Ipv4NetworkConfigurator {
            @display("p=125,100");
        } // network autoconfiguration

        constellation_creator: ConstellationCreator {
            @display("p=125,250;i=block/broadcast");
        }

        cstl_routing_table: CstlRoutingTable {
            @display("p=125,400");
        }

        mobility_orchestrator: MobilityOrchestrator {
            @display("p=125,550");
        }

        topology_control: <default("DynamicTopologyControl")> like ITopologyControl {
            @display("p=125,700");
        }

        visualizer: IntegratedVisualizer {
            @display("p=-128,875.0");
        }

}
