/*
 * RoutingBase.cc
 *
 * Created on: Feb 04, 2023
 *     Author: Robin Ohs
 */

#include "RoutingBase.h"

namespace flora {
namespace routing {

void RoutingBase::initialize(int stage) {
    if (stage == inet::INITSTAGE_LOCAL) {
        topologyControl = check_and_cast<topologycontrol::TopologyControlBase*>(getSystemModule()->getSubmodule("topologyControl"));
        sat = check_and_cast<SatelliteRouting*>(getParentModule());
        sender = check_and_cast<satellite::PacketSender*>(getParentModule()->getSubmodule("packetHandler"));

        satId = sat->getId();
    }
}

void RoutingBase::handleMaxHopsReached(inet::Packet* pkt) {
    EV_DEBUG << "Dropping: " << pkt << " has reached max hops." << endl;
    sender->dropPacket(pkt, PacketDropReason::HOP_LIMIT_REACHED, false);
}

int RoutingBase::getGroundlinkIndex(int satelliteId, int groundstationId) {
    std::set<int> gsSatellites = getConnectedSatellites(groundstationId);

    if (flora::core::utils::set::contains(gsSatellites, satelliteId)) {
        return topologyControl->getGroundstationSatConnection(groundstationId, satelliteId).satGateIndex;
    }
    return -1;
}

inet::Packet* RoutingBase::createControlPacketBase(const char* name, int dstSat, int dstGs, int ttl) {
    auto pkt = new Packet(name);

    pkt->addTagIfAbsent<inet::CreationTimeTag>();
    pkt->addTagIfAbsent<inet::QueueingTimeTag>();
    pkt->addTagIfAbsent<inet::ProcessingTimeTag>();
    pkt->addTagIfAbsent<inet::TransmissionTimeTag>();
    pkt->addTagIfAbsent<inet::PropagationTimeTag>();

    int64_t now = flora::core::utils::getMillisSinceEpoch();
    pkt->addTag<ProcessPacketTag>()->setTime(now);

    // create constellation specific tag, required for hop handling and statistic recording
    auto routingTag = pkt->addTagIfAbsent<routing::CstRoutingTag>();
    routingTag->setType(flora::routing::CstPacketType::CONTROL);
    routingTag->setSrcSat(satId);
    routingTag->setDstSat(dstSat);
    routingTag->setDstGs(dstGs);
    routingTag->setMaxHops(ttl);
    Hop hop = routing::Hop();
    hop.type = routing::HopType::SAT;
    hop.id = satId;
    hop.lat = sat->getLatitude();
    hop.lon = sat->getLongitude();
    hop.alt = (int)round(sat->getAltitude());
    routingTag->appendRoute(hop);
    return pkt;
}

std::set<int> const& RoutingBase::getConnectedSatellites(int groundStationId) const {
    if (topologyControl == nullptr) error("Error in RoutingBase::GetGroundStationConnections(): topologyControl is nullptr. Did you call initialize on RoutingBase?");
    return topologyControl->getGroundstationInfo(groundStationId)->getSatellites();
}

}  // namespace routing
}  // namespace flora