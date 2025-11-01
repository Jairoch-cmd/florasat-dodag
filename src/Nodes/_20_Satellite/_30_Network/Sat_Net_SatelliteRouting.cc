/*
 * Sat_Net_SatelliteRouting.cc
 *
 *  Created on: Mar 20, 2023
 *      Author: Robin Ohs
 */

#include "Sat_Net_SatelliteRouting.h"

namespace satellite {

Define_Module(Sat_Net_SatelliteRouting);

void Sat_Net_SatelliteRouting::initialize(int stage) {
    Sat_Net_SatelliteRouting::initialize(stage);

    if (stage == inet::INITSTAGE_LOCAL) {
        // subscribe to dropped packets
        subscribe(packetSentSignal, this);
        subscribe(packetReceivedSignal, this);

        subscribe(controlPacketSentSignal, this);
        subscribe(controlPacketReceivedSignal, this);

        subscribe(packetDroppedSignal, this);

        // queue
        subscribe(packetPushedSignal, this);
        subscribe(packetPulledSignal, this);

        // cached pointers
        packetRecorder = check_and_cast<statistics::PacketRecorder *>(getSystemModule()->getSubmodule("packetRecorder"));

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

        droppedMaxHopCountStats.setName("dropped max hops");
        droppedFullQueueCountStats.setName("dropped full queue");
        droppedIfDownCountStats.setName("dropped inf down");
        droppedNoRouteCountStats.setName("dropped unroutable");
    }
}

void Sat_Net_SatelliteRouting::finish() {
    Sat_Net_SatelliteRouting::finish();

    EV << "Packet Sent: " << numPacketSent << " | Bytes: " << bytesPacketSent << endl;
    EV << "Packet Received: " << numPacketReceived << endl;

    EV << "Control Packet Sent: " << numControlPacketSent << " | Bytes: " << bytesControlPacketSent << endl;
    EV << "Control Packet Received: " << numControlPacketReceived << endl;

    EV << "Dropped Full Queue: " << numDroppedFullQueue << endl;
    EV << "Dropped Max Hops: " << numDroppedMaxHop << endl;
    EV << "Dropped If Down: " << numDroppedIfDown << endl;
    EV << "Dropped No Route: " << numDroppedNoRoute << endl;
}

void Sat_Net_SatelliteRouting::receiveSignal(cComponent *source, simsignal_t signalID, cObject *obj, cObject *details) {
    if (signalID == packetDroppedSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        auto reason = static_cast<inet::PacketDropDetails *>(details);
        handlePacketDropped(source, pkt, reason);
    } else if (signalID == packetSentSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        numPacketSent++;
        bytesPacketSent += pkt->getTotalLength();
    } else if (signalID == packetReceivedSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        numPacketReceived++;
    } else if (signalID == controlPacketSentSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        numControlPacketSent++;
        bytesControlPacketSent += pkt->getTotalLength();
    } else if (signalID == controlPacketReceivedSignal) {
        auto pkt = static_cast<inet::Packet *>(obj);
        numControlPacketReceived++;
        packetRecorder->recordPacket(pkt);
    } else if (signalID == packetPushedSignal) {
        // record queue size if it was pushed to main satellite queue
        if (source->getParentModule()->getId() == cSimpleModule::getId()) {
            EV_DEBUG << "Handle packet pushed" << endl;
            queueSize++;
            packetRecorder->recordQueueSize(satId, queueSize);
        }
    } else if (signalID == packetPulledSignal) {
        // record packet if it was pulled from main satellite queue
        if (source->getParentModule()->getId() == cSimpleModule::getId()) {
            EV_DEBUG << "Handle packet pulled" << endl;
            queueSize--;
            packetRecorder->recordQueueSize(satId, queueSize);
        }
    } else {
        error("Unhandled received signal.");
    }
}

void Sat_Net_SatelliteRouting::handlePacketDropped(cComponent *source, inet::Packet *pkt, inet::PacketDropDetails *reason) {
    EV_DEBUG << "Dropped: " << pkt << " | Reason: " << reason->getReason() << EV_ENDL;
    if (reason->getReason() == PacketDropReason::HOP_LIMIT_REACHED) {
        numDroppedMaxHop++;
        droppedMaxHopCountStats.record(numDroppedMaxHop);
    } else if (reason->getReason() == PacketDropReason::QUEUE_OVERFLOW) {
        EV_DEBUG << "Handle queue overflow" << endl;
        numDroppedFullQueue++;
        droppedFullQueueCountStats.record(numDroppedFullQueue);
        // record packet if it was from main satellite queue
        if (source->getParentModule()->getId() == cSimpleModule::getId()) {
            queueSize--;
            packetRecorder->recordQueueSize(satId, queueSize);
        }
    } else if (reason->getReason() == PacketDropReason::INTERFACE_DOWN) {
        numDroppedIfDown++;
        droppedIfDownCountStats.record(numDroppedIfDown);
    } else if (reason->getReason() == PacketDropReason::NO_ROUTE_FOUND) {
        numDroppedNoRoute++;
        droppedNoRouteCountStats.record(numDroppedNoRoute);
    } else {
        error("Unhandled drop reason: %d", reason->getReason());
    }
    packetRecorder->recordPacket(pkt, reason->getReason());
}

}  // namespace satellite
