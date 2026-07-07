#include "inet/common/packet/Packet.h"
#include "inet/common/InitStages.h"

#include "Sta_Dlk_Statistics.h"
#include "Global/Messages/_20_Data_Link/KiWanMacFrame_m.h"

namespace mac {

// Initialize static member variables
std::unordered_map<int, bool> Sta_Dlk_Statistics::sharedUniqueFrames;
std::unordered_map<int, int> Sta_Dlk_Statistics::sharedRepetitionCounts;
std::unordered_map<int, int> Sta_Dlk_Statistics::sharedAllRepetitionCounts;
std::unordered_map<int, std::unordered_set<int>> Sta_Dlk_Statistics::sharedFrameUniqueRepetitions;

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
    if (stage == inet::INITSTAGE_LOCAL) {
        gsId = getParentModule()->getParentModule()->getIndex();

        totalPacketsReceived = 0;
        packetsReceivedDuplicate = 0;

        totalSendingDelay = 0;
        totalGenerationDelay = 0;
        uniquePacketsReceived = 0;

        endToEndStatistics = par("endToEndStatistics").boolValue();

        if (endToEndStatistics) {
            allSendingDelayVector = new cOutVector("All Nodes Sending Delay");
            allGenerationDelayVector = new cOutVector("All Nodes Generation Delay");
            uniqueRepetitionsPerMessageVector = new cOutVector("Unique Repetitions Per Message");
        }

        EV_INFO << "Sta_Dlk_Statistics initialized at GS "
                << gsId
                << " (end-to-end statistics: "
                << (endToEndStatistics ? "enabled" : "disabled")
                << ")"
                << endl;
    }
}

void Sta_Dlk_Statistics::handleMessage(cMessage *msg) {
    inet::Packet *pkt = dynamic_cast<inet::Packet *>(msg);

    if (!pkt) {
        EV_WARN << "Sta_Dlk_Statistics received non-packet message, deleting" << endl;
        delete msg;
        return;
    }

    EV_INFO << "GS " << gsId << " received MAC frame: "
            << pkt->getName()
            << ", size: "
            << pkt->getByteLength()
            << " bytes"
            << endl;

    totalPacketsReceived++;

    inet::Packet *pktCopy = pkt->dup();

    bool foundFrame = false;
    const KiWanFrame* frame = nullptr;

    if (pktCopy->hasAtFront<KiWanFrame>()) {
        frame = pktCopy->peekAtFront<KiWanFrame>().get();
        foundFrame = true;
    } else {
        EV_INFO << "  KiWanFrame not at front, trying to find it..." << endl;

        while (pktCopy->getTotalLength() > b(0) && !foundFrame) {
            auto chunk = pktCopy->peekAtFront<inet::Chunk>();

            EV_INFO << "  Found chunk of type: "
                    << chunk->getClassName()
                    << endl;

            auto header = pktCopy->popAtFront();

            EV_INFO << "  Removed header: "
                    << header->getClassName()
                    << endl;

            if (pktCopy->hasAtFront<KiWanFrame>()) {
                frame = pktCopy->peekAtFront<KiWanFrame>().get();
                foundFrame = true;

                EV_INFO << "  Found KiWanFrame after removing headers" << endl;
            }
        }
    }

    if (foundFrame) {
        if (endToEndStatistics) {
            int frameId = frame->getId();
            int repetition = frame->getRepetition();

            EV_DETAIL << "Processing frame ID: "
                      << frameId
                      << endl;

            sharedFrameUniqueRepetitions[frameId].insert(repetition);

            EV_DETAIL << "  Unique repetitions seen for frame "
                      << frameId
                      << ": "
                      << sharedFrameUniqueRepetitions[frameId].size()
                      << endl;

            sharedAllRepetitionCounts[repetition]++;

            EV_INFO << "  All-arrivals repetition count for repetition "
                    << repetition
                    << ": "
                    << sharedAllRepetitionCounts[repetition]
                    << endl;

            if (sharedUniqueFrames.find(frameId) == sharedUniqueFrames.end()) {
                sharedUniqueFrames[frameId] = true;

                sharedRepetitionCounts[repetition]++;

                EV_INFO << "  Frame repetition number (unique): "
                        << repetition
                        << endl;

                simtime_t currentTime = simTime();
                simtime_t sentTime = frame->getSentAt();
                simtime_t generatedTime = frame->getQueuedAt();

                double sendingDelay = (currentTime - sentTime).dbl();
                double generationDelay = (currentTime - generatedTime).dbl();

                totalSendingDelay += sendingDelay;
                totalGenerationDelay += generationDelay;
                uniquePacketsReceived++;

                EV_INFO << "  Frame sent time: "
                        << sentTime
                        << ", generated time: "
                        << generatedTime
                        << ", current time: "
                        << currentTime
                        << ", sending delay: "
                        << sendingDelay
                        << ", generation delay: "
                        << generationDelay
                        << " seconds"
                        << endl;

                int senderId = frame->getSrcId();

                EV_INFO << "  Frame source node ID: "
                        << senderId
                        << endl;

                allSendingDelayVector->record(sendingDelay);
                allGenerationDelayVector->record(generationDelay);

                if (sendingDelayVectors.find(senderId) == sendingDelayVectors.end()) {
                    std::string vectorName =
                        "Sending Delay for Node " + std::to_string(senderId);

                    sendingDelayVectors[senderId] =
                        new cOutVector(vectorName.c_str());

                    std::string genVectorName =
                        "Generation Delay for Node " + std::to_string(senderId);

                    generationDelayVectors[senderId] =
                        new cOutVector(genVectorName.c_str());
                }

                sendingDelayVectors[senderId]->record(sendingDelay);
                generationDelayVectors[senderId]->record(generationDelay);

                EV_INFO << "  Received unique frame with ID: "
                        << frameId
                        << endl;
            } else {
                packetsReceivedDuplicate++;

                EV_INFO << "  Received duplicate frame with ID: "
                        << frameId
                        << endl;
            }
        }
    } else {
        EV_WARN << "  Could not find KiWanFrame in packet!" << endl;
    }

    delete pktCopy;
    delete pkt;
}

void Sta_Dlk_Statistics::finish() {
    recordScalar("TotalPacketsReceived", totalPacketsReceived);

    if (endToEndStatistics) {
        recordScalar("DuplicatePacketsReceived", packetsReceivedDuplicate);
        recordScalar("UniqueFramesReceived", (int)sharedUniqueFrames.size());

        recordScalar(
            "AverageSendingDelay",
            uniquePacketsReceived > 0
                ? totalSendingDelay / uniquePacketsReceived
                : 0
        );

        recordScalar(
            "AveragePacketLifetime",
            uniquePacketsReceived > 0
                ? totalGenerationDelay / uniquePacketsReceived
                : 0
        );

        recordScalar("UniquePacketsReceivedLocal", uniquePacketsReceived);

        for (const auto& pair : sharedRepetitionCounts) {
            int repetition = pair.first;
            int count = pair.second;

            std::string scalarName =
                "messagesReceivedAtRepetition" + std::to_string(repetition);

            recordScalar(scalarName.c_str(), count);
        }

        for (const auto& pair : sharedAllRepetitionCounts) {
            int repetition = pair.first;
            int count = pair.second;

            std::string scalarName =
                "allArrivalsAtRepetition" + std::to_string(repetition);

            recordScalar(scalarName.c_str(), count);
        }
    }

    EV_INFO << "========== GS METRICS SUMMARY ==========" << endl;
    EV_INFO << "GS ID: " << gsId << endl;
    EV_INFO << "Total packets received: " << totalPacketsReceived << endl;
    EV_INFO << "Unique packets received locally: " << uniquePacketsReceived << endl;
    EV_INFO << "Duplicate packets received: " << packetsReceivedDuplicate << endl;

    if (uniquePacketsReceived > 0) {
        EV_INFO << "Average sending delay: "
                << totalSendingDelay / uniquePacketsReceived
                << " s"
                << endl;

        EV_INFO << "Average packet lifetime: "
                << totalGenerationDelay / uniquePacketsReceived
                << " s"
                << endl;
    }

    EV_INFO << "=======================================" << endl;

    EV_INFO << "Sta_Dlk_Statistics statistics recorded for GS "
            << gsId
            << endl;
}

} // namespace mac
