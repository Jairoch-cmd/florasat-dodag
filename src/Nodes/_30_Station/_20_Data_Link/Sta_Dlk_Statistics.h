#ifndef STA_DLK_STATISTICS_H_
#define STA_DLK_STATISTICS_H_

#include <limits>
#include <map>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include <omnetpp.h>

#include "inet/common/packet/Packet.h"

using namespace omnetpp;

namespace mac {

class Sta_Dlk_Statistics : public cSimpleModule {
public:
    virtual ~Sta_Dlk_Statistics();

protected:
    virtual int numInitStages() const override {
        return inet::NUM_INIT_STAGES;
    }

    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

private:
    int gsId = -1;

    bool endToEndStatistics = false;

    /*
     * Local statistics for this particular Ground Station.
     */
    int totalPacketsReceived = 0;
    int packetsNotFoundKiWanFrame = 0;
    int packetsReceivedDuplicate = 0;

    double totalSendingDelay = 0;
    double totalGenerationDelay = 0;

    int uniquePacketsReceived = 0;

    /*
     * Packet keys already received by this particular GS.
     */
    std::unordered_set<std::string> localReceivedPackets;

    /*
     * Every packet/transmission that reached at least one GS.
     */
    static std::unordered_set<std::string> sharedDeliveredPackets;

    /*
     * Ground Stations reached by each packet.
     */
    static std::unordered_map<
        std::string,
        std::unordered_set<int>
    > sharedGroundStationsPerPacket;

    /*
     * Total number of copies received for every packet key.
     */
    static std::unordered_map<
        std::string,
        int
    > sharedArrivalCountsPerPacket;

    /*
     * First-arrival latency for every packet.
     */
    static std::unordered_map<
        std::string,
        double
    > sharedFirstArrivalDelay;

    /*
     * Global accumulated values.
     */
    static long long sharedTotalArrivals;

    static double sharedTotalFirstArrivalDelay;
    static double sharedMinimumFirstArrivalDelay;
    static double sharedMaximumFirstArrivalDelay;

    /*
     * Repetition statistics.
     */
    static std::unordered_map<int, int> sharedRepetitionCounts;
    static std::unordered_map<int, int> sharedAllRepetitionCounts;

    static std::unordered_map<
        std::string,
        std::unordered_set<int>
    > sharedFrameUniqueRepetitions;

    /*
     * Per-node delay vectors.
     */
    std::map<int, cOutVector *> sendingDelayVectors;
    std::map<int, cOutVector *> generationDelayVectors;

    cOutVector *allSendingDelayVector = nullptr;
    cOutVector *allGenerationDelayVector = nullptr;
    cOutVector *uniqueRepetitionsPerMessageVector = nullptr;
};

} // namespace mac

#endif /* STA_DLK_STATISTICS_H_ */
