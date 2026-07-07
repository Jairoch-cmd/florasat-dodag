#ifndef KIWANGSMAC_H_
#define KIWANGSMAC_H_

#include <omnetpp.h>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include "inet/common/packet/Packet.h"

using namespace omnetpp;

namespace mac {

class Sta_Dlk_Statistics : public cSimpleModule {
public:
    virtual ~Sta_Dlk_Statistics();

protected:
    virtual int numInitStages() const override { return inet::NUM_INIT_STAGES; }
    virtual void initialize(int stage) override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

private:
    int gsId;

    bool endToEndStatistics;

    int totalPacketsReceived = 0;
    int packetsNotFoundKiWanFrame = 0;
    int packetsReceivedDuplicate = 0;

    double totalSendingDelay = 0;
    double totalGenerationDelay = 0;
    int uniquePacketsReceived = 0;

    static std::unordered_map<int, bool> sharedUniqueFrames;
    static std::unordered_map<int, int> sharedRepetitionCounts;
    static std::unordered_map<int, int> sharedAllRepetitionCounts;
    static std::unordered_map<int, std::unordered_set<int>> sharedFrameUniqueRepetitions;

    std::map<int, cOutVector*> sendingDelayVectors;
    std::map<int, cOutVector*> generationDelayVectors;

    cOutVector* allSendingDelayVector = nullptr;
    cOutVector* allGenerationDelayVector = nullptr;
    cOutVector* uniqueRepetitionsPerMessageVector = nullptr;
};

}

#endif
