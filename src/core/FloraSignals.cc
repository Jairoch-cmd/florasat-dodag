/*
 * FloraSignals.cc
 *
 * Created on: Jul 19, 2023
 *     Author: Robin Ohs
 */

#include "FloraSignals.h"

namespace flora {

simsignal_t controlPacketSentSignal = cComponent::registerSignal("controlPacketSent");
simsignal_t controlPacketReceivedSignal = cComponent::registerSignal("controlPacketReceived");

}