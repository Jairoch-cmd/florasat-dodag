#include "StoreAndForward.h"

namespace routing {

Define_Module(StoreAndForward);

StoreAndForward::StoreAndForward() {
    sdrModel = new SdrModel();
    isConnectedToGroundStation = false;
    EV_INFO << "StoreAndForward created" << endl;
}

StoreAndForward::~StoreAndForward() {
    delete sdrModel;
    EV_INFO << "StoreAndForward destroyed" << endl;
}

void StoreAndForward::handlePacket(inet::Packet* pkt) {
    Enter_Method("handlePacket");
    
    auto tag = pkt->getTag<routing::CstRoutingTag>();
    int dstGs = tag->getDstGs();
    
    EV_INFO << "Handling packet: ID=" << pkt->getId() << " destGS=" << dstGs << endl;
    
    // Check if connected to any ground station
    if (isConnectedToGroundStation) {
        // Connected to a ground station, forward the packet immediately
        EV_INFO << "Connected to a ground station, forwarding immediately regardless of destination" << endl;
        
        // Find the first available ground station
        int connectedGsId = -1;
        int numGs = topologyControl->getNumberOfGroundstations();
        for (int gsId = 0; gsId < numGs; gsId++) {
            if (getGroundlinkIndex(satId, gsId) != -1) {
                connectedGsId = gsId;
                break;
            }
        }
        
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, connectedGsId);
        return;
    }
    
    // Not connected to any ground station, store for later
    EV_INFO << "Not connected to any ground station, storing packet" << endl;
    bool stored = sdrModel->enqueuePacket(pkt);
    if (!stored) {
        // If storage failed (queue full), drop the packet
        EV_WARN << "Storage queue full, dropping packet ID=" << pkt->getId() << endl;
        sender->dropPacket(pkt, PacketDropReason::QUEUE_OVERFLOW, true);
    }
}

void StoreAndForward::setGroundStationConnected(bool connected) {
    // Check if this is a new connection to a ground station
    bool newConnection = !isConnectedToGroundStation && connected;
    
    EV_INFO << "Ground station connection state change: " << (isConnectedToGroundStation ? "connected" : "disconnected") 
            << " -> " << (connected ? "connected" : "disconnected") << endl;
    
    // Update connection status
    isConnectedToGroundStation = connected;
    
    // If this is a new connection, check for stored packets
    if (newConnection) {
        EV_INFO << "New ground station connection detected, checking stored packets" << endl;
        checkAndForwardStoredPackets();
    }
}

void StoreAndForward::checkAndForwardStoredPackets() {
    // Only proceed if we have a ground station connection
    if (!isConnectedToGroundStation) {
        EV_INFO << "Not connected to any ground station, skipping stored packet forwarding" << endl;
        return;
    }
    
    // Find the first available ground station
    int connectedGsId = -1;
    int numGs = topologyControl->getNumberOfGroundstations();
    for (int gsId = 0; gsId < numGs; gsId++) {
        if (getGroundlinkIndex(satId, gsId) != -1) {
            connectedGsId = gsId;
            break;
        }
    }
    
    if (connectedGsId == -1) {
        EV_WARN << "Ground station connection flag is true but no actual connection found" << endl;
        return;
    }
    
    EV_INFO << "Beginning forwarding of stored packets to ground station " << connectedGsId << endl;
    int forwardedCount = 0;
    
    // Forward all stored packets to the connected ground station
    inet::Packet* pkt = nullptr;
    while ((pkt = sdrModel->dequeueNextPacket()) != nullptr) {
        auto tag = pkt->getTag<routing::CstRoutingTag>();
        int dstGs = tag->getDstGs();
        
        EV_INFO << "Processing stored packet: ID=" << pkt->getId() << " destGS=" << dstGs 
                << ", forwarding to available GS=" << connectedGsId << endl;
        
        sender->sendMessage(pkt, ISLDirection::GROUNDLINK, false, connectedGsId);
        forwardedCount++;
    }
    
    EV_INFO << "Finished forwarding stored packets: " << forwardedCount << " forwarded to GS " 
            << connectedGsId << endl;
}

void StoreAndForward::handleTopologyChange(bool topologyChanges) {
    Enter_Method("handleTopologyChange");
    
    EV_INFO << "Handling topology change, topologyChanges=" << (topologyChanges ? "true" : "false") << endl;
    
    // Check for ground station connectivity
    bool connectedToAnyGS = false;
    int numGs = topologyControl->getNumberOfGroundstations();
    
    for (int gsId = 0; gsId < numGs; gsId++) {
        if (getGroundlinkIndex(satId, gsId) != -1) {
            EV_INFO << "Connected to ground station GS=" << gsId << endl;
            connectedToAnyGS = true;
            break;
        }
    }
    
    if (!connectedToAnyGS) {
        EV_INFO << "Not connected to any ground station" << endl;
    }
    
    // Update connection status and forward packets if needed
    setGroundStationConnected(connectedToAnyGS);
}

}
}
