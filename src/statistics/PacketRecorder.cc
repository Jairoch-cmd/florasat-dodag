/*
 * PacketRecorder.h
 *
 * Created on: Aug 07, 2023
 *     Author: Robin Ohs
 */

#include "PacketRecorder.h"

namespace flora {
namespace statistics {

Define_Module(PacketRecorder);

/** Class */
PacketRecorder::PacketRecorder() {
}

PacketRecorder::~PacketRecorder() {
}

/** OMNETPP */
void PacketRecorder::initialize() {
    filename = std::to_string(intrand(9999999)) + "-" + par("fileName").stdstringValue();

    std::ofstream myFile;

    myFile.open(filename);

    // write header
    myFile << "type,dropReason,size,srcSat,dstSat,srcGs,dstGs,hops,created,recorded,queueDelay,procDelay,transDelay,propDelay";
    myFile << "\n";

    myFile.close();
}

void PacketRecorder::finish() {
    // writeCsv();
}

void PacketRecorder::handleMessage(cMessage *msg) {
    error("Unsupported");
}

/** IMPLEMENTATION */
void PacketRecorder::recordPacket(inet::Packet *packet, PacketDropReason reason) {
    auto routingTag = packet->getTag<routing::CstRoutingTag>();

    routing::CstPacketType type = routingTag->getType();

    inet::units::values::B size = packet->getTotalLength();

    int srcSat = routingTag->getSrcSat();
    int dstSat = routingTag->getDstSat();

    int srcGs = routingTag->getSrcGs();
    int dstGs = routingTag->getDstGs();

    int hops = routingTag->getHops();

    simtime_t created = packet->getTag<inet::CreationTimeTag>()->getCreationTime();
    simtime_t recorded = simTime();

    // Queuing delay
    int64_t queueDelay = 0;
    auto queueingTag = packet->getTag<inet::QueueingTimeTag>();
    for (size_t i = 0; i < queueingTag->getTotalTimesArraySize(); i++) {
        queueDelay += queueingTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }

    // Processing delay
    int64_t procDelay = 0;
    auto procTag = packet->getTag<inet::ProcessingTimeTag>();
    for (size_t i = 0; i < procTag->getTotalTimesArraySize(); i++) {
        procDelay += procTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }

    // Transmission delay
    int64_t transDelay = 0;
    auto transTag = packet->getTag<inet::TransmissionTimeTag>();
    for (size_t i = 0; i < transTag->getTotalTimesArraySize(); i++) {
        transDelay += transTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }

    // Propagation delay
    int64_t propDelay = 0;
    auto propTag = packet->getTag<inet::PropagationTimeTag>();
    for (size_t i = 0; i < propTag->getTotalTimesArraySize(); i++) {
        propDelay += propTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }

    PacketRepr pkt = PacketRepr{
        type,
        reason,
        size.get(),
        srcSat,
        dstSat,
        srcGs,
        dstGs,
        hops,
        created.inUnit(SimTimeUnit::SIMTIME_US),
        recorded.inUnit(SimTimeUnit::SIMTIME_US),
        queueDelay,
        procDelay,
        transDelay,
        propDelay};

    packets.emplace_back(pkt);

    numPackets++;

    if(numPackets >= 10000) {
        writeCsv();
    }
}

void PacketRecorder::writeCsv() {
    std::ofstream myFile;

    myFile.open(filename, std::ios_base::app);

    for (PacketRepr &pkt : packets) {
        // type
        if (pkt.type == routing::CstPacketType::NORMAL) {
            myFile << "N";
        } else if (pkt.type == routing::CstPacketType::CONTROL) {
            myFile << "C";
        } else {
            error("UNSUPPORTED");
        }
        // reason
        myFile << "," << pkt.reason;
        // size
        myFile << "," << pkt.size;
        // src/dst
        myFile << "," << pkt.srcSat;
        myFile << "," << pkt.dstSat;
        myFile << "," << pkt.srcGs;
        myFile << "," << pkt.dstGs;
        // hops
        myFile << "," << pkt.hops;
        // times
        myFile << "," << pkt.created;
        myFile << "," << pkt.recorded;
        // delays
        myFile << "," << pkt.queueDelay;
        myFile << "," << pkt.procDelay;
        myFile << "," << pkt.transDelay;
        myFile << "," << pkt.propDelay;

        myFile << "\n";
    }

    packets.clear();
    numPackets = 0;

    myFile.close();
}

}  // namespace statistics
}  // namespace flora