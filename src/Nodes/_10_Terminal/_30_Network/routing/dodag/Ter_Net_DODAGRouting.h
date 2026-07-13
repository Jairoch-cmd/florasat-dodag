/*
 * Ter_Net_DODAGRouting.h
 *
 *  Created on: Jun 23, 2026
 *      Author: Jairo Chacana
 */

#ifndef NODES__10_TERMINAL__30_NETWORK_ROUTING_DODAG_TER_NET_DODAGROUTING_H_
#define NODES__10_TERMINAL__30_NETWORK_ROUTING_DODAG_TER_NET_DODAGROUTING_H_

#include <vector>
#include <string>
#include <set>

#include "inet/common/packet/Packet.h"
#include "Global/Utilities/Utils.h"
#include "Global/Utilities/utils/VectorUtils.h"
#include "Global/Messages/_30_Network/DDRARoutingHeader_m.h"
#include "Global/Messages/_30_Network/SendOnTag_m.h"
#include "Nodes/_10_Terminal/_30_Network/routing/ddra/Ter_Net_DDRARouting.h"
#include "omnetpp.h"
#include "Global/Base/_30_Network/FailedLink.h"
#include "Global/Topology_Control/ConstellationTopologyControl.h"

using namespace topologycontrol;
using namespace omnetpp;
using namespace routing;

namespace routing {

namespace dodag {

}
struct DodagCandidateRoute {
    int firstSat = -1;
    int lastSat = -1;
    int dstGs = -1;
    int distance = INT_MAX;
};

class Ter_Net_DODAGRouting : public Ter_Net_DDRARouting {

protected:
    std::vector<std::vector<int>> costMatrix;
    std::set<int> congestedSats;
    std::vector<FailedLink> failedLinks;
    std::set<int> knownUnroutableSats;

    int numberOfCopies = 1;

    // Estructuras base para el futuro DODAG
    std::vector<DodagCandidateRoute> candidateRoutes;
    std::vector<DodagCandidateRoute> selectedReplicationRoutes;

    int replicationFactor = 2;

    std::vector<int> visibleSatellites;
    std::vector<int> dodagParent;
    std::vector<int> dodagRank;
    int rootSatellite = -1;
    int selectedGroundStation = -1;

public:
    virtual void handlePacket(inet::Packet *pkt) override;
    virtual void prepareSendPacket(inet::Packet *pkt, int firstSat, int lastSat, int dstGs) override;
    virtual void receivePacket(inet::Packet *pkt) override;
    virtual void handleTopologyChange(bool topologyChanges) override;
    virtual void handleTopologyChangeDevices(bool topologyChanges) override;

    const std::vector<int>& getVisibleSatellites() const;

    const std::vector<DodagCandidateRoute>& getSelectedReplicationRoutes() const;

protected:
    virtual void initialize(int stage) override;
    void recalculateRoutes();
    void recalculateRoutesDevices();

    // Futuro núcleo del algoritmo DODAG
    void buildDodag(int rootSatellite);
};



}

#endif /* NODES__10_TERMINAL__30_NETWORK_ROUTING_DODAG_TER_NET_DODAGROUTING_H_ */
