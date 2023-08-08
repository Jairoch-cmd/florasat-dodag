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
    fileStats.close();
    fileRoutes.close();
}

/** OMNETPP */
void PacketRecorder::initialize() {
    // read configuration parameters
    std::string constName = par("constName").stdstringValue();
    std::string algName = par("algName").stdstringValue();
    std::string simName = par("simName").stdstringValue();
    std::string repetition = par("repetition").stdstringValue();

    // create folder structure
    std::string baseBath = "results/" + algName;
    if (mkdir(baseBath.c_str(), 0777) && errno != EEXIST) {
        error("mkdir failed: %s", strerror(errno));
    }
    baseBath = baseBath + "/" + constName;
    if (mkdir(baseBath.c_str(), 0777) && errno != EEXIST) {
        error("mkdir failed: %s", strerror(errno));
    }
    baseBath = baseBath + "/" + simName;
    if (mkdir(baseBath.c_str(), 0777) && errno != EEXIST) {
        error("mkdir failed: %s", strerror(errno));
    }
    baseBath = baseBath + "/" + repetition;
    std::string filenameStats = baseBath + ".stats.csv";
    std::string filenameRoutes = baseBath + ".routes.csv";

    // write header for stats file
    std::ofstream fileStatsTmp;
    fileStatsTmp.open(filenameStats);
    fileStatsTmp << "pid,type,dropReason,size,srcSat,dstSat,srcGs,dstGs,hops,created,recorded,queueDelay,procDelay,transDelay,propDelay";
    fileStatsTmp << "\n";
    fileStatsTmp.close();

    // write header for route file
    std::ofstream fileRouteTmp;
    fileRouteTmp.open(filenameRoutes);
    fileRouteTmp << "pid,type,id,lat,long";
    fileRouteTmp << "\n";
    fileRouteTmp.close();

    // open files for appending
    fileStats.open(filenameStats, std::ios_base::app);
    fileRoutes.open(filenameRoutes, std::ios_base::app);
}

void PacketRecorder::finish() {
}

void PacketRecorder::handleMessage(cMessage *msg) {
    error("Unsupported");
}

/** IMPLEMENTATION */
void PacketRecorder::recordPacket(inet::Packet *packet, PacketDropReason reason) {
    auto routingTag = packet->getTag<routing::CstRoutingTag>();

    msgid_t pid = packet->getId();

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
        EV << transTag->getTotalTimes(i) << endl;
        transDelay += transTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }

    // Propagation delay
    int64_t propDelay = 0;
    auto propTag = packet->getTag<inet::PropagationTimeTag>();
    for (size_t i = 0; i < propTag->getTotalTimesArraySize(); i++) {
        propDelay += propTag->getTotalTimes(i).inUnit(SimTimeUnit::SIMTIME_US);
    }

    // write statistics
    // id
    fileStats << pid;
    // type
    if (type == routing::CstPacketType::NORMAL) {
        fileStats << ","
                  << "N";
    } else if (type == routing::CstPacketType::CONTROL) {
        fileStats << ","
                  << "C";
    } else {
        error("UNSUPPORTED PKTTYPE %d", type);
    }
    // reason
    fileStats << "," << reason;
    // size
    fileStats << "," << size.get();
    // src/dst
    fileStats << "," << srcSat;
    fileStats << "," << dstSat;
    fileStats << "," << srcGs;
    fileStats << "," << dstGs;
    // hops
    fileStats << "," << hops;
    // times
    fileStats << "," << created.inUnit(SimTimeUnit::SIMTIME_US);
    fileStats << "," << recorded.inUnit(SimTimeUnit::SIMTIME_US);
    // delays
    fileStats << "," << queueDelay;
    fileStats << "," << procDelay;
    fileStats << "," << transDelay;
    fileStats << "," << propDelay;
    fileStats << "\n";

    // write route
    for (size_t i = 0; i < routingTag->getRouteArraySize(); i++) {
        auto hop = routingTag->getRoute(i);
        // id
        fileRoutes << pid;
        // type
        if (hop.type == routing::HopType::GS) {
            fileRoutes << ","
                       << "G";
        } else if (hop.type == routing::HopType::SAT) {
            fileRoutes << ","
                       << "S";
        } else {
            error("UNSUPPORTED HOPTYPE %d", hop.type);
        }
        fileRoutes << "," << hop.id;
        fileRoutes << "," << round(hop.lat * 100) / 100;
        fileRoutes << "," <<  round(hop.lon * 100) / 100;

        fileRoutes << "\n";
    }
}

}  // namespace statistics
}  // namespace flora