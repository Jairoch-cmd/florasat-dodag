/*
 * Sat_Net_DODAGRouting.h
 *
 *  Created on: Jun 26, 2026
 *      Author: Jairo Chacana
 */

#ifndef NODES__20_SATELLITE__30_NETWORK_ROUTING_DODAG_SAT_NET_DODAGROUTING_H_
#define NODES__20_SATELLITE__30_NETWORK_ROUTING_DODAG_SAT_NET_DODAGROUTING_H_

#include <set>
#include <string>
#include <vector>
#include <climits>

#include "Nodes/_20_Satellite/_30_Network/Routing/ddra/Sat_Net_DDRARouting.h"

namespace routing {

class Sat_Net_DODAGRouting : public Sat_Net_DDRARouting {
private:
    // Used to avoid processing the same replicated packet more than once.
    std::set<std::string> seenPackets;

protected:
    virtual void initialize(int stage) override;

    /*
     * New DODAG representation:
     *
     * dodagParentByGs[gsId][satId] = parent satellite of satId in the DODAG
     *                               oriented toward Ground Station gsId.
     *
     * dodagRankByGs[gsId][satId] = cost/rank of satId toward Ground Station gsId.
     */
    std::vector<std::vector<int>> dodagParentByGs;
    std::vector<std::vector<int>> dodagRankByGs;

    /*
     * For compatibility/debug with the previous implementation.
     * These can still be useful to print the selected DODAG for the current packet.
     */
    std::vector<int> dodagParent;
    std::vector<int> dodagRank;

    // Rebuild all Ground-Station-oriented DODAGs after topology changes.
    void recalculateRoutes();

    // Select the closest Ground Station for the current satellite.
    int getBestGroundStationForCurrentSat() const;

    // Return the parent satellite for this satellite in the DODAG of dstGs.
    int getParentTowardGroundStation(int dstGs) const;

public:
    virtual void handleTopologyChange(bool topologyChanges) override;
    virtual void handlePacket(inet::Packet *pkt) override;
};

}

#endif /* NODES__20_SATELLITE__30_NETWORK_ROUTING_DODAG_SAT_NET_DODAGROUTING_H_ */
