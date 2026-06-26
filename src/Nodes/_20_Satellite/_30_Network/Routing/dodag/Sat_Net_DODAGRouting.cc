/*
 * Sat_Net_DODAGRouting.cc
 *
 *  Created on: Jun 26, 2026
 *      Author: Jairo Chacana
 */

#include "Sat_Net_DODAGRouting.h"

namespace routing {

Define_Module(Sat_Net_DODAGRouting);

void Sat_Net_DODAGRouting::initialize(int stage) {
    Sat_Net_DDRARouting::initialize(stage);

    EV << "******** SAT DODAG initialize stage = "
       << stage
       << " satId = "
       << satId
       << endl;
}

}
