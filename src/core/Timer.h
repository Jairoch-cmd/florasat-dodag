/*
 * Timer.h
 *
 *  Created on: Apr 06, 2023
 *      Author: Robin Ohs
 */

#ifndef __FLORA_CORE_TIMER_H_
#define __FLORA_CORE_TIMER_H_

#include <omnetpp.h>

#include <chrono>

using namespace std::chrono;

namespace flora {
namespace core {

class Timer {
   public:
    Timer() {
        reset();
    }

    float getTime() {
        time_point<high_resolution_clock> now = high_resolution_clock::now();
        return duration_cast<std::chrono::nanoseconds>(now - start).count();
    }

    double getMicroSeconds() {
        time_point<high_resolution_clock> now = high_resolution_clock::now();
        return duration_cast<std::chrono::microseconds>(now - start).count();
    }

    omnetpp::simtime_t getElapsedSimTime() {
        int64_t procTime = (int64_t)round(getMicroSeconds());
        return omnetpp::SimTime(procTime, omnetpp::SimTimeUnit::SIMTIME_US);
    }

    void reset() {
        start = high_resolution_clock::now();
    }

   private:
    time_point<high_resolution_clock> start;
};

}  // namespace core
}  // namespace flora

#endif  // __FLORA_CORE_THREADPOOL_H_