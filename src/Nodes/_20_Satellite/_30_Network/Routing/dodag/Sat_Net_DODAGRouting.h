/*
 * Sat_Net_DODAGRouting.h
 *
 *  Created on: Jun 26, 2026
 *      Author: Jairo Chacana
 */

#include <set>
#include <string>

#ifndef NODES__20_SATELLITE__30_NETWORK_ROUTING_DODAG_SAT_NET_DODAGROUTING_H_
#define NODES__20_SATELLITE__30_NETWORK_ROUTING_DODAG_SAT_NET_DODAGROUTING_H_

#include "Nodes/_20_Satellite/_30_Network/Routing/ddra/Sat_Net_DDRARouting.h"

namespace routing {

class Sat_Net_DODAGRouting : public Sat_Net_DDRARouting {
    std::set<std::string> seenPackets;

public:
    virtual void handleTopologyChange(bool topologyChanges) override;
    virtual void handlePacket(inet::Packet *pkt) override;

protected:
    virtual void initialize(int stage) override;

    std::vector<int> dodagParent;
    std::vector<int> dodagRank;

    void recalculateRoutes();

};

}

#endif /* NODES__20_SATELLITE__30_NETWORK_ROUTING_DODAG_SAT_NET_DODAGROUTING_H_ */
