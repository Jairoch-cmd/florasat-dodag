/*
 * Sat_Net.cc
 *
 *  Created on: Oct 27, 2025
 *      Author: root
 */


#include "Sat_Net.h"

namespace satellite {

Define_Module(Sat_Net);

void Sat_Net::initialize(int stage){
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

Sat_Net::~Sat_Net() {
    cancelAndDelete(procFinishedMsg);
}

void Sat_Net::finish(){

}

void Sat_Net::handleMessage(cMessage *msg){

}

void Sat_Net::sendMessage(Packet *pkt, isldirection::ISLDirection dir, bool silent, int dstGs) {

}

void Sat_Net::dropPacket(Packet *dropPkt, PacketDropReason reason, bool silent) {

}

void Sat_Net::handleCanPullPacketChanged(cGate *gate) {

}

void Sat_Net::handlePullPacketProcessed(Packet *packet, cGate *gate, bool successful) {

}

const char *Sat_Net::resolveDirective(char directive) const {

}
void Sat_Net::collectPacket() {

}
}


