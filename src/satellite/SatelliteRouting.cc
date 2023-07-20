/*
 * SatelliteRouting.cc
 *
 *  Created on: Mar 20, 2023
 *      Author: Robin Ohs
 */

#include "satellite/SatelliteRouting.h"

namespace flora {
namespace satellite {

Define_Module(SatelliteRouting);

void SatelliteRouting::initialize(int stage) {
    SatelliteRoutingBase::initialize(stage);

    if (stage == inet::INITSTAGE_LOCAL) {
        // subscribe to dropped packets
        subscribe(packetSentSignal, this);
        subscribe(packetReceivedSignal, this);

        subscribe(controlPacketSentSignal, this);
        subscribe(controlPacketReceivedSignal, this);

        subscribe(packetDroppedSignal, this);

        // statistics
        numPacketSent = 0;
        bytesPacketSent = B(0);
        numPacketReceived = 0;

        numControlPacketSent = 0;
        bytesControlPacketSent = B(0);
        numControlPacketReceived = 0;

        numDroppedMaxHop = 0;
        numDroppedFullQueue = 0;
        numDroppedIfDown = 0;
        numDroppedNoRoute = 0;

        // WATCH(numReceived);
        // WATCH(numSent);
        // WATCH(numControlPktReceived);
        // WATCH(numControlPktSent);
        // WATCH(bytesControlPktSent);

        // WATCH(numDroppedMaxHop);
        // WATCH(numDroppedFullQueue);
        // WATCH(numDroppedIfDown);
        // WATCH(numDroppedNoRoute);

        // receivedCountStats.setName("receivedCountStats");
        // droppedMaxHopCountStats.setName("droppedMaxHopCountStats");
        // droppedFullQueueCountStats.setName("droppedFullQueueCountStats");
        // droppedIfDownCountStats.setName("droppedIfDownCountStats");
    }
}

void SatelliteRouting::finish() {
    SatelliteRoutingBase::finish();

    EV << "Packet Sent: " << numPacketSent << " | Bytes: " << bytesPacketSent << endl;
    EV << "Packet Received: " << numPacketReceived << endl;

    EV << "Control Packet Sent: " << numControlPacketSent << " | Bytes: " << bytesControlPacketSent << endl;
    EV << "Control Packet Received: " << numControlPacketReceived << endl;

    EV << "Dropped Full Queue: " << numDroppedFullQueue << endl;
    EV << "Dropped Max Hops: " << numDroppedMaxHop << endl;
    EV << "Dropped If Down: " << numDroppedIfDown << endl;
    EV << "Dropped No Route: " << numDroppedNoRoute << endl;

    // recordScalar("#received", numReceived);
    // recordScalar("#droppedFullQueue", numDroppedFullQueue);
    // recordScalar("#droppedMaxHops", numDroppedMaxHop);
    // recordScalar("#droppedMaxHops", numDroppedIfDown);

    droppedMaxHopCountStats.recordAs("dropped max hops");
    droppedFullQueueCountStats.recordAs("dropped full queue");
    droppedIfDownCountStats.recordAs("dropped inf down");
    droppedNoRouteCountStats.recordAs("dropped unroutable");
}

void SatelliteRouting::receiveSignal(cComponent *source, simsignal_t signalID, cObject *obj, cObject *details) {
    if (signalID == packetDroppedSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        auto reason = static_cast<inet::PacketDropDetails *>(details);
        handlePacketDropped(pkt, reason);
    } else if (signalID == packetSentSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        numPacketSent++;
        bytesPacketSent += pkt->getTotalLength();
    } else if (signalID == packetReceivedSignal) {
        numPacketReceived++;
    } else if (signalID == controlPacketSentSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        numControlPacketSent++;
        bytesControlPacketSent += pkt->getTotalLength();
    } else if (signalID == controlPacketReceivedSignal) {
        numControlPacketReceived++;
    } else {
        error("Unhandled received signal.");
    }
}

void SatelliteRouting::handlePacketDropped(inet::Packet *pkt, inet::PacketDropDetails *reason) {
    EV_INFO << "Dropped: " << pkt << " | Reason: " << reason->getReason() << EV_ENDL;
    if (reason->getReason() == PacketDropReason::HOP_LIMIT_REACHED) {
        numDroppedMaxHop++;
        droppedMaxHopCountStats.collect(numDroppedMaxHop);
    } else if (reason->getReason() == PacketDropReason::QUEUE_OVERFLOW) {
        numDroppedFullQueue++;
        droppedFullQueueCountStats.collect(numDroppedFullQueue);
    } else if (reason->getReason() == PacketDropReason::INTERFACE_DOWN) {
        numDroppedIfDown++;
        droppedIfDownCountStats.collect(numDroppedIfDown);
    } else if (reason->getReason() == PacketDropReason::NO_ROUTE_FOUND) {
        numDroppedNoRoute++;
        droppedNoRouteCountStats.collect(numDroppedNoRoute);
    } else {
        error("Unhandled drop reason: %d", reason->getReason());
    }
}

}  // namespace satellite
}  // namespace flora