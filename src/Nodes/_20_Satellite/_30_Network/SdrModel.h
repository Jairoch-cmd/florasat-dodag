#ifndef SDR_MODEL_H
#define SDR_MODEL_H

#include <deque>
#include "inet/common/packet/Packet.h"

class SdrModel {
public:
    SdrModel();
    virtual ~SdrModel();
    
    // Enqueue a packet for storage
    bool enqueuePacket(inet::Packet* packet);
    
    // Dequeue the next packet for transmission
    inet::Packet* dequeueNextPacket();
    
    // Check if there are packets in the queue
    bool hasPackets() const { return !packetQueue.empty(); }
    
    // Get the current queue size
    int getQueueSize() const { return packetQueue.size(); }
    
    // Set the maximum queue size
    void setMaxQueueSize(int size) { maxQueueSize = size; }

private:
    std::deque<inet::Packet*> packetQueue;
    int maxQueueSize;
};

#endif // SDR_MODEL_H