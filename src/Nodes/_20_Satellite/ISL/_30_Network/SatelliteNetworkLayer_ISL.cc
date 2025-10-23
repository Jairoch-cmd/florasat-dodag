/*
 * SatelliteNetworkLayer_ISL.cc
 *
 *  Created on: Oct 20, 2025
 *      Author: root
 */

#include "SatelliteNetworkLayer_ISL.h"

namespace satellite {

Define_Module(SatelliteNetworkLayer_ISL);

void SatelliteNetworkLayer_ISL::initialize(int stage){
    ClockUserModuleMixin::initialize(stage);
    /*
    if (stage == inet::INITSTAGE_LOCAL) {
        parentModule   = check_and_cast<SatelliteRouting *>(getParentModule());
        queue          = check_and_cast<inet::queueing::PacketQueue *>(getParentModule()->getSubmodule("queue"));
        routing        = check_and_cast<routing::RoutingBase *>(getParentModule()->getSubmodule("routing"));
        tc             = check_and_cast<TopologyControlBase *>(getSystemModule()->getSubmodule("topologyControl"));
        packetRecorder = check_and_cast<statistics::PacketRecorder *>(getSystemModule()->getSubmodule("packetRecorder"));

        procFinishedMsg = new cMessage("PROC-FINISHED");

        numDroppedPackets = 0;
        WATCH(numDroppedPackets);

        satIndex                 = parentModule->getId();
        maxQueueSize             = parentModule->getSubmodule("queue")->par("packetCapacity").intValue();
        processingDelayParameter = &par("processingDelay");
        ackDelayParameter        = &par("ackDelay");


        MacProtocolType protocol = protocolFromString(getSystemModule()->par("macProtocol").stringValue());

        if (protocol == LORAWAN) {
            EV << "LORAWAN selected" << endl;
        }
        if (protocol == KMAC) {
            EV << "KMAC selected" << endl;
        }
        if(protocol == TMAC){
            EV << "TMAC selected"<<endl;
        }

        connectToGroundByNic = getSystemModule()->par("connectToGroundByNic").boolValue();
    }
    */
}

SatelliteNetworkLayer_ISL::~SatelliteNetworkLayer_ISL() {
    cancelAndDelete(procFinishedMsg);
}

void SatelliteNetworkLayer_ISL::finish(){

}

void SatelliteNetworkLayer_ISL::handleMessage(cMessage *msg){

}

void SatelliteNetworkLayer_ISL::sendMessage(Packet *pkt, isldirection::ISLDirection dir, bool silent, int dstGs) {

}

void SatelliteNetworkLayer_ISL::dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) {

}

void SatelliteNetworkLayer_ISL::handleCanPullPacketChanged(cGate *gate) {

}

void SatelliteNetworkLayer_ISL::handlePullPacketProcessed(Packet *packet, cGate *gate, bool successful) {

}

const char *SatelliteNetworkLayer_ISL::resolveDirective(char directive) const {

}
void SatelliteNetworkLayer_ISL::collectPacket() {

}
}


