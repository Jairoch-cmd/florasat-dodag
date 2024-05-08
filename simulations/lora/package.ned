//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

package florasat.simulations.lora;

import florasat.orbit.constellation.ConstellationCreator;
import florasat.orbit.constellation.topologycontrol.ITopologyControl;
import florasat.orbit.common.MobilityOrchestrator;
import florasat.ground.station.GroundStation;
import florasat.networklayer.common.CstlRoutingTable;
import florasat.LoRa.base.LoRaNode;
import florasat.LoRa.LoRaPhy.LoRaMedium;

import inet.visualizer.common.IntegratedVisualizer;
import inet.networklayer.configurator.ipv4.Ipv4NetworkConfigurator;

@license(LGPL);
network Lora
{
    parameters:
        @display("bgb=2160,1080;bgi=background_earth,s");
        int num_groundstations;
        int num_loranodes;

    submodules:
        groundstation[num_groundstations]: GroundStation {
            @display("p=700,700");
        }

        loRaNodes[num_loranodes]: LoRaNode {
            @display("p=700,550;is=vs");
        }

        loRaMedium: LoRaMedium {
            @display("p=125,875");
        }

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
