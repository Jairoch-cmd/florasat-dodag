#include "LayerForwarder.h"

#include <cstring>

using namespace omnetpp;

namespace florasat {
Define_Module(LayerForwarder);

void LayerForwarder::initialize() {
    if (hasGate("upperOut") && !hasGate("upperIn")) {
        throw cRuntimeError("LayerForwarder '%s' has upperOut gate but no upperIn gate", getFullPath().c_str());
    }
    if (hasGate("lowerOut") && !hasGate("lowerIn")) {
        throw cRuntimeError("LayerForwarder '%s' has lowerOut gate but no lowerIn gate", getFullPath().c_str());
    }
}

void LayerForwarder::handleMessage(cMessage *msg) {
    cGate *arrival = msg->getArrivalGate();
    const char *arrivalName = arrival ? arrival->getName() : "";

    auto forward = [this](cMessage *m, const char *gateName) {
        if (!hasGate(gateName)) {
            EV_WARN << "Dropping message because gate '" << gateName << "' is not present\n";
            delete m;
            return;
        }

        int size = gateSize(gateName);
        if (size <= 1) {
            send(m, gateName);
        } else {
            for (int i = 0; i < size; ++i) {
                cMessage *copy = (i == size - 1) ? m : m->dup();
                send(copy, gateName, i);
            }
        }
    };

    if (strcmp(arrivalName, "upperIn") == 0) {
        forward(msg, hasGate("lowerOut") ? "lowerOut" : "upperOut");
    } else if (strcmp(arrivalName, "lowerIn") == 0) {
        forward(msg, hasGate("upperOut") ? "upperOut" : "lowerOut");
    } else {
        EV_WARN << "Dropping message received on unexpected gate '" << arrivalName << "'\n";
        delete msg;
    }
}

} // namespace florasat
