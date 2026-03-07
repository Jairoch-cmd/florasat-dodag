#!/bin/bash

#RAAN_VALUES=(210 200 190 180 170)
cd /home/ylnner/Documents/omnet++/omnetpp-6.0.3/projects/florasat_v4_ult/simulations/Test_Individual/
pwd

RAAN_VALUES=(210 200 190 180 170)

for raan in "${RAAN_VALUES[@]}"
do
    echo "====================================================="
    echo "Iniciando simulacion con raan = $raan"
    echo "====================================================="

opp_run -m -f "Test_Individual_pass_1.ini" -u Cmdenv \
    -n "../../src:..:../../../../samples/inet4.3/src:../../../../samples/inet4.3/examples:../../../../samples/inet4.3/tutorials:../../../../samples/inet4.3/showcases" \
    -x "inet.emulation;inet.showcases.visualizer.osg;inet.showcases.emulation;inet.clock.common;inet.clock.model;inet.visualizer.osg;inet.examples.voipstream;inet.clock.oscillator;inet.examples.emulation;inet.transportlayer.tcp_lwip;inet.applications.voipstream;inet.clock.base;inet.examples.clock;inet.transportlayer.tcp_nsc" \
    --image-path="../../images:../../../../samples/inet4.3/images" \
    -l "../../src/florasat" \
    -l "../../../../samples/inet4.3/src/INET" \
    "--*.satellite[0].NoradModule.raan=$raan" \
    "--*.stats_raan=$raan" \
    "--*.stats_altitude=600"

done

echo "Todas las simulaciones han terminado."



