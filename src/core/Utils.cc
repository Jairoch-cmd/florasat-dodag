/*
 * PacketGenerator.cc
 *
 *  Created on: Mar 23, 2023
 *      Author: Robin Ohs
 */

#include "Utils.h"

namespace flora {
namespace core {
namespace utils {

int randomNumber(omnetpp::cModule* mod, int start, int end, int excluded) {
    int rn = mod->intuniform(start, end);
    while (rn == excluded) {
        rn = mod->intuniform(start, end);
    }
    return rn;
}

int64_t getMillisSinceEpoch() {
    return (int64_t)round(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now().time_since_epoch()).count());
}

omnetpp::simtime_t getSimtimeSinceStartMillis(int64_t start) {
    return omnetpp::SimTime(core::utils::getMillisSinceEpoch() - start, omnetpp::SimTimeUnit::SIMTIME_US);
}

double roundTo(double value, int decimals) {
    int multiplicator = std::pow(10, decimals);
    return round(value * multiplicator) / multiplicator;
}

}  // namespace utils
}  // namespace core
}  // namespace flora
