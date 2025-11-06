#ifndef STORE_AND_FORWARD_H
#define STORE_AND_FORWARD_H

#include <vector>
#include <string>
#include "inet/common/packet/Packet.h"
#include "Global/Base/_30_Network/Base_Routing.h"
#include "SdrModel.h"

namespace routing {

class StoreAndForward : public Base_Routing {
public:
    StoreAndForward();
    virtual ~StoreAndForward();
    
    virtual void handlePacket(inet::Packet* pkt) override;
    virtual void handleTopologyChange(bool topologyChanges) override;

    
    // Function to update the ground station connection status
    void setGroundStationConnected(bool connected);
    
    // Check and forward any stored packets
    void checkAndForwardStoredPackets();

    

protected:
    SdrModel* sdrModel;                 // Storage model for packets
    bool isConnectedToGroundStation;    // Connection status
};
}

#endif