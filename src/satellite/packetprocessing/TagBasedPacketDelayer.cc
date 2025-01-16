/*
 * TagBasedPacketDelayer.cc
 *
 *  Created on: Aug 28, 2023
 *      Author: Robin Ohs
 */

#include "TagBasedPacketDelayer.h"

namespace flora {
namespace satellite {
namespace packetprocessing {

Define_Module(TagBasedPacketDelayer);

void TagBasedPacketDelayer::handleMessage(cMessage *message) {
    if (message->isSelfMessage()) {
        auto packet = check_and_cast<Packet *>(message);
        auto tag = packet->addTagIfAbsent<flora::satellite::QueueInsertionTimeTag>();
        tag->setInsertionTime(simTime());
        pushOrSendPacket(packet, outputGate, consumer);
    } else
        PacketPusherBase::handleMessage(message);
}

void TagBasedPacketDelayer::pushPacket(Packet *packet, cGate *gate) {
    Enter_Method("pushPacket");
    take(packet);

    auto tag = packet->removeTag<DelayPacketTag>();
    simtime_t delay = tag->getDelay();
    EV_DEBUG << "Delaying packet " << packet->getId() << " for " << delay << endl;
    scheduleAfter(delay, packet);
    handlePacketProcessed(packet);
    updateDisplayString();
}

}  // namespace packetprocessing
}  // namespace satellite
}  // namespace flora