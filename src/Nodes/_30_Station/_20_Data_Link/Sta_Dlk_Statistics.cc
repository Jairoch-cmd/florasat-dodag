#include "Sta_Dlk_Statistics.h"

#include <algorithm>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>

#include "inet/common/InitStages.h"
#include "inet/common/packet/Packet.h"


#include "Global/Messages/_20_Data_Link/KiWanMacFrame_m.h"

namespace mac {

/*
 * Initialize shared global structures.
 */
std::unordered_set<std::string>
    Sta_Dlk_Statistics::sharedDeliveredPackets;

std::unordered_map<
    std::string,
    std::unordered_set<int>
> Sta_Dlk_Statistics::sharedGroundStationsPerPacket;

std::unordered_map<
    std::string,
    int
> Sta_Dlk_Statistics::sharedArrivalCountsPerPacket;

std::unordered_map<
    std::string,
    double
> Sta_Dlk_Statistics::sharedFirstArrivalDelay;

long long
    Sta_Dlk_Statistics::sharedTotalArrivals = 0;

double
    Sta_Dlk_Statistics::sharedTotalFirstArrivalDelay = 0.0;

double
    Sta_Dlk_Statistics::sharedMinimumFirstArrivalDelay =
        std::numeric_limits<double>::max();

double
    Sta_Dlk_Statistics::sharedMaximumFirstArrivalDelay = 0.0;

std::unordered_map<int, int>
    Sta_Dlk_Statistics::sharedRepetitionCounts;

std::unordered_map<int, int>
    Sta_Dlk_Statistics::sharedAllRepetitionCounts;

std::unordered_map<
    std::string,
    std::unordered_set<int>
> Sta_Dlk_Statistics::sharedFrameUniqueRepetitions;


Define_Module(Sta_Dlk_Statistics);

Sta_Dlk_Statistics::~Sta_Dlk_Statistics() {
    delete allSendingDelayVector;
    delete allGenerationDelayVector;
    delete uniqueRepetitionsPerMessageVector;

    for (auto& pair : sendingDelayVectors) {
        delete pair.second;
    }

    for (auto& pair : generationDelayVectors) {
        delete pair.second;
    }
}

void Sta_Dlk_Statistics::initialize(int stage) {
    if (stage != inet::INITSTAGE_LOCAL) {
        return;
    }

    gsId =
        getParentModule()
            ->getParentModule()
            ->getIndex();

    totalPacketsReceived = 0;
    packetsNotFoundKiWanFrame = 0;
    packetsReceivedDuplicate = 0;

    totalSendingDelay = 0.0;
    totalGenerationDelay = 0.0;

    uniquePacketsReceived = 0;

    localReceivedPackets.clear();

    /*
     * Reset global static statistics at the beginning of the simulation.
     *
     * Only GS 0 performs this operation, preventing every GS from
     * repeatedly clearing the shared structures.
     */
    if (gsId == 0) {
        sharedDeliveredPackets.clear();
        sharedGroundStationsPerPacket.clear();
        sharedArrivalCountsPerPacket.clear();
        sharedFirstArrivalDelay.clear();

        sharedRepetitionCounts.clear();
        sharedAllRepetitionCounts.clear();
        sharedFrameUniqueRepetitions.clear();

        sharedTotalArrivals = 0;

        sharedTotalFirstArrivalDelay = 0.0;

        sharedMinimumFirstArrivalDelay =
            std::numeric_limits<double>::max();

        sharedMaximumFirstArrivalDelay = 0.0;


    }

    endToEndStatistics =
        par("endToEndStatistics").boolValue();

    if (endToEndStatistics) {
        allSendingDelayVector =
            new cOutVector(
                "All Nodes Sending Delay"
            );

        allGenerationDelayVector =
            new cOutVector(
                "All Nodes Generation Delay"
            );

        uniqueRepetitionsPerMessageVector =
            new cOutVector(
                "Unique Repetitions Per Message"
            );
    }

    EV_INFO << "Sta_Dlk_Statistics initialized at GS "
            << gsId
            << " (end-to-end statistics: "
            << (
                endToEndStatistics
                    ? "enabled"
                    : "disabled"
            )
            << ")"
            << endl;
}

void Sta_Dlk_Statistics::handleMessage(
    cMessage *msg
) {
    inet::Packet *pkt =
        dynamic_cast<inet::Packet *>(msg);

    if (pkt == nullptr) {
        EV_WARN << "Sta_Dlk_Statistics received "
                << "non-packet message, deleting"
                << endl;

        delete msg;
        return;
    }

    EV_INFO << "GS "
            << gsId
            << " received MAC frame: "
            << pkt->getName()
            << ", size: "
            << pkt->getByteLength()
            << " bytes"
            << endl;

    totalPacketsReceived++;

    inet::Packet *pktCopy =
        pkt->dup();

    bool foundFrame = false;

    const KiWanFrame *frame =
        nullptr;

    if (
        pktCopy->hasAtFront<KiWanFrame>()
    ) {
        frame =
            pktCopy
                ->peekAtFront<KiWanFrame>()
                .get();

        foundFrame = true;

    } else {
        EV_INFO << "  KiWanFrame not at front, "
                << "trying to find it..."
                << endl;

        while (
            pktCopy->getTotalLength() > b(0) &&
            !foundFrame
        ) {
            auto chunk =
                pktCopy
                    ->peekAtFront<inet::Chunk>();

            EV_INFO << "  Found chunk of type: "
                    << chunk->getClassName()
                    << endl;

            auto removedHeader =
                pktCopy->popAtFront();

            EV_INFO << "  Removed header: "
                    << removedHeader->getClassName()
                    << endl;

            if (
                pktCopy->hasAtFront<KiWanFrame>()
            ) {
                frame =
                    pktCopy
                        ->peekAtFront<KiWanFrame>()
                        .get();

                foundFrame = true;

                EV_INFO << "  Found KiWanFrame after "
                        << "removing headers"
                        << endl;
            }
        }
    }

    if (!foundFrame || frame == nullptr) {
        packetsNotFoundKiWanFrame++;

        EV_WARN << "  Could not find KiWanFrame "
                << "in packet!"
                << endl;

        delete pktCopy;
        delete pkt;

        return;
    }

    if (!endToEndStatistics) {
        delete pktCopy;
        delete pkt;

        return;
    }

    const int frameId =
        frame->getId();

    const int senderId =
        frame->getSrcId();

    const int repetition =
        frame->getRepetition();

    const simtime_t sentTime =
        frame->getSentAt();

    const simtime_t generatedTime =
        frame->getQueuedAt();

    const simtime_t currentTime =
        simTime();




    std::ostringstream keyStream;

    keyStream
        << senderId
        << "_"
        << frameId
        << "_"
        << repetition
        << "_"
        << sentTime.raw();

    const std::string packetKey =
        keyStream.str();




    EV_DETAIL << "Processing packet key: "
              << packetKey
              << endl;

    /*
     * Every physical arrival at every GS increases the total
     * number of received copies.
     */
    sharedTotalArrivals++;

    sharedArrivalCountsPerPacket[packetKey]++;

    /*
     * Register this Ground Station as one of the distinct GS
     * reached by the packet.
     */
    sharedGroundStationsPerPacket[packetKey]
        .insert(gsId);

    /*
     * Existing repetition-related statistics.
     */
    sharedFrameUniqueRepetitions[packetKey]
        .insert(repetition);

    sharedAllRepetitionCounts[repetition]++;

    EV_INFO << "  All-arrivals repetition count for repetition "
            << repetition
            << ": "
            << sharedAllRepetitionCounts[repetition]
            << endl;

    /*
     * Local uniqueness:
     *
     * A packet is locally unique if this particular GS has not
     * received it before. It may still have reached another GS.
     */
    bool firstArrivalAtThisGs =
        localReceivedPackets
            .insert(packetKey)
            .second;

    double sendingDelay =
        (currentTime - sentTime).dbl();

    double generationDelay =
        (currentTime - generatedTime).dbl();

    if (firstArrivalAtThisGs) {
        uniquePacketsReceived++;

        totalSendingDelay +=
            sendingDelay;

        totalGenerationDelay +=
            generationDelay;

        allSendingDelayVector
            ->record(sendingDelay);

        allGenerationDelayVector
            ->record(generationDelay);

        if (
            sendingDelayVectors.find(senderId) ==
            sendingDelayVectors.end()
        ) {
            std::string sendingVectorName =
                "Sending Delay for Node " +
                std::to_string(senderId);

            sendingDelayVectors[senderId] =
                new cOutVector(
                    sendingVectorName.c_str()
                );

            std::string generationVectorName =
                "Generation Delay for Node " +
                std::to_string(senderId);

            generationDelayVectors[senderId] =
                new cOutVector(
                    generationVectorName.c_str()
                );
        }

        sendingDelayVectors[senderId]
            ->record(sendingDelay);

        generationDelayVectors[senderId]
            ->record(generationDelay);

        EV_INFO << "  First arrival of packet "
                << packetKey
                << " at GS "
                << gsId
                << endl;

    } else {
        packetsReceivedDuplicate++;

        EV_INFO << "  Local duplicate packet "
                << packetKey
                << " at GS "
                << gsId
                << endl;
    }

    /*
     * Global first arrival:
     *
     * This block executes only for the first copy that reaches
     * any Ground Station in the entire constellation.
     */
    bool firstArrivalAtAnyGs =
        sharedDeliveredPackets
            .insert(packetKey)
            .second;

    if (firstArrivalAtAnyGs) {
        sharedFirstArrivalDelay[packetKey] =
            sendingDelay;

        sharedTotalFirstArrivalDelay +=
            sendingDelay;

        sharedMinimumFirstArrivalDelay =
            std::min(
                sharedMinimumFirstArrivalDelay,
                sendingDelay
            );

        sharedMaximumFirstArrivalDelay =
            std::max(
                sharedMaximumFirstArrivalDelay,
                sendingDelay
            );

        sharedRepetitionCounts[repetition]++;

        EV_INFO << "  [DODAG METRICS] First GS reached by packet "
                << packetKey
                << " = GS "
                << gsId
                << endl;

        EV_INFO << "  [DODAG METRICS] First-GS latency = "
                << sendingDelay
                << " s"
                << endl;
    }

    EV_INFO << "  [DODAG METRICS] Packet "
            << packetKey
            << " has reached "
            << sharedGroundStationsPerPacket[packetKey].size()
            << " distinct GS and produced "
            << sharedArrivalCountsPerPacket[packetKey]
            << " total arrival(s)"
            << endl;

    delete pktCopy;
    delete pkt;
}

void Sta_Dlk_Statistics::finish() {
    /*
     * Local GS statistics.
     */
    recordScalar(
        "TotalPacketsReceived",
        totalPacketsReceived
    );

    recordScalar(
        "PacketsWithoutKiWanFrame",
        packetsNotFoundKiWanFrame
    );

    if (endToEndStatistics) {
        recordScalar(
            "LocalDuplicatePacketsReceived",
            packetsReceivedDuplicate
        );

        recordScalar(
            "UniquePacketsReceivedAtThisGs",
            uniquePacketsReceived
        );

        recordScalar(
            "AverageSendingDelayAtThisGs",
            uniquePacketsReceived > 0
                ? totalSendingDelay /
                    uniquePacketsReceived
                : 0.0
        );

        recordScalar(
            "AveragePacketLifetimeAtThisGs",
            uniquePacketsReceived > 0
                ? totalGenerationDelay /
                    uniquePacketsReceived
                : 0.0
        );

        for (
            const auto& pair :
            sharedRepetitionCounts
        ) {
            int repetition =
                pair.first;

            int count =
                pair.second;

            std::string scalarName =
                "messagesReceivedAtRepetition" +
                std::to_string(repetition);

            recordScalar(
                scalarName.c_str(),
                count
            );
        }

        for (
            const auto& pair :
            sharedAllRepetitionCounts
        ) {
            int repetition =
                pair.first;

            int count =
                pair.second;

            std::string scalarName =
                "allArrivalsAtRepetition" +
                std::to_string(repetition);

            recordScalar(
                scalarName.c_str(),
                count
            );
        }
    }

    EV_INFO << "========== GS METRICS SUMMARY =========="
            << endl;

    EV_INFO << "GS ID: "
            << gsId
            << endl;

    EV_INFO << "Total arrivals at this GS: "
            << totalPacketsReceived
            << endl;

    EV_INFO << "Unique packet keys at this GS: "
            << uniquePacketsReceived
            << endl;

    EV_INFO << "Local duplicate arrivals: "
            << packetsReceivedDuplicate
            << endl;

    if (uniquePacketsReceived > 0) {
        EV_INFO << "Average sending delay at this GS: "
                << totalSendingDelay /
                    uniquePacketsReceived
                << " s"
                << endl;

        EV_INFO << "Average packet lifetime at this GS: "
                << totalGenerationDelay /
                    uniquePacketsReceived
                << " s"
                << endl;
    }

    EV_INFO << "========================================"
            << endl;

    /*
     * Record and print global metrics only once.
     *
     * All packets have already been processed when finish() begins,
     * so GS 0 can safely summarize the shared static structures.
     */
    if (
        gsId == 0 &&
        endToEndStatistics
    ) {
        const int deliveredPackets =
            static_cast<int>(
                sharedDeliveredPackets.size()
            );

        double redundancyFactor = 0.0;

        double averageDistinctGs = 0.0;

        int minimumDistinctGs = 0;
        int maximumDistinctGs = 0;

        long long totalDistinctGs = 0;

        if (deliveredPackets > 0) {
            redundancyFactor =
                static_cast<double>(
                    sharedTotalArrivals
                ) /
                deliveredPackets;

            minimumDistinctGs =
                std::numeric_limits<int>::max();

            for (
                const auto& pair :
                sharedGroundStationsPerPacket
            ) {
                int gsCount =
                    static_cast<int>(
                        pair.second.size()
                    );

                totalDistinctGs +=
                    gsCount;

                minimumDistinctGs =
                    std::min(
                        minimumDistinctGs,
                        gsCount
                    );

                maximumDistinctGs =
                    std::max(
                        maximumDistinctGs,
                        gsCount
                    );
            }

            averageDistinctGs =
                static_cast<double>(
                    totalDistinctGs
                ) /
                deliveredPackets;
        }

        double averageFirstGsLatency =
            deliveredPackets > 0
                ? sharedTotalFirstArrivalDelay /
                    deliveredPackets
                : 0.0;

        double minimumFirstGsLatency =
            deliveredPackets > 0
                ? sharedMinimumFirstArrivalDelay
                : 0.0;

        double maximumFirstGsLatency =
            deliveredPackets > 0
                ? sharedMaximumFirstArrivalDelay
                : 0.0;



        recordScalar(
            "DODAG_GlobalDeliveredPackets",
            deliveredPackets
        );

        recordScalar(
            "DODAG_GlobalTotalArrivals",
            static_cast<double>(
                sharedTotalArrivals
            )
        );

        recordScalar(
            "DODAG_RedundancyFactor",
            redundancyFactor
        );

        recordScalar(
            "DODAG_AverageDistinctGsReached",
            averageDistinctGs
        );

        recordScalar(
            "DODAG_MinimumDistinctGsReached",
            minimumDistinctGs
        );

        recordScalar(
            "DODAG_MaximumDistinctGsReached",
            maximumDistinctGs
        );

        recordScalar(
            "DODAG_AverageFirstGsLatency",
            averageFirstGsLatency
        );

        recordScalar(
            "DODAG_MinimumFirstGsLatency",
            minimumFirstGsLatency
        );

        recordScalar(
            "DODAG_MaximumFirstGsLatency",
            maximumFirstGsLatency
        );




        EV_INFO << endl;
        EV_INFO << "========== GLOBAL DODAG METRICS =========="
                << endl;

        EV_INFO << "Delivered packet transmissions: "
                << deliveredPackets
                << endl;

        EV_INFO << "Total copies received by all GS: "
                << sharedTotalArrivals
                << endl;

        EV_INFO << "Redundancy factor: "
                << redundancyFactor
                << " copies per delivered packet"
                << endl;

        EV_INFO << "Average distinct GS reached: "
                << averageDistinctGs
                << endl;

        EV_INFO << "Minimum distinct GS reached: "
                << minimumDistinctGs
                << endl;

        EV_INFO << "Maximum distinct GS reached: "
                << maximumDistinctGs
                << endl;

        EV_INFO << "Average latency to first GS: "
                << averageFirstGsLatency
                << " s"
                << endl;

        EV_INFO << "Minimum latency to first GS: "
                << minimumFirstGsLatency
                << " s"
                << endl;

        EV_INFO << "Maximum latency to first GS: "
                << maximumFirstGsLatency
                << " s"
                << endl;

        EV_INFO << "=========================================="
                << endl;


    }

    EV_INFO << "Sta_Dlk_Statistics statistics recorded for GS "
            << gsId
            << endl;
}

} // namespace mac
