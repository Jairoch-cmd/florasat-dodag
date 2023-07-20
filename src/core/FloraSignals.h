/*
 * FloraSignals.h
 *
 * Created on: Jul 19, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_CORE_FLORASIGNALS_H_
#define __FLORA_CORE_FLORASIGNALS_H_

#include <omnetpp.h>

using namespace omnetpp;

namespace flora {
/**
 * Signals for publish/subscribe mechanisms.
 */

extern simsignal_t controlPacketSentSignal, controlPacketReceivedSignal;

}  // namespace flora

#endif  // __FLORA_CORE_FLORASIGNALS_H_