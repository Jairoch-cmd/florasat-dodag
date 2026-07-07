/*
 * Ter_Net_TerminalRouting.cc
 *
 *  Created on: Feb 4, 2026
 *      Author: ylnner
 */

#include "Nodes/_10_Terminal/_30_Network/routing/dodag/Ter_Net_DODAGRouting.h"
#include <vector>

#include "Ter_Net_TerminalRouting.h"
#include <string>

namespace terminal{

Define_Module(Ter_Net_TerminalRouting);


void Ter_Net_TerminalRouting::initialize(int stage){
    cSimpleModule::initialize(stage);


    if (stage == inet::INITSTAGE_LOCAL) {
        routingModule = nullptr;


    } else if (stage == inet::INITSTAGE_NETWORK_LAYER) {
        cModule *parent = getParentModule();
        if (parent) {
            std::string routingType = par("routingType").stdstringValue();
            /*if (routingType == "Ter_Null_Routing"){
                return;
            }*/
            routingModule = check_and_cast<routing::Ter_Base_Routing *>(getSubmodule("routing"));
        }
        if (!routingModule) {
            throw cRuntimeError("Ter_Net_TerminalRouting: Could not find routing module");
        }
    }
}

void Ter_Net_TerminalRouting::handleMessage(cMessage *msg) {
    Packet *pkt = check_and_cast<Packet *>(msg);

    if (!routingModule) {
        EV_ERROR << "Routing module not available, dropping packet" << endl;
        return;
    }

    auto dodagRouting =
        dynamic_cast<routing::Ter_Net_DODAGRouting *>(routingModule);

    if (dodagRouting) {
        const auto& routes = dodagRouting->getSelectedReplicationRoutes();

        if (!routes.empty()) {
            EV << "[DODAG REPLICATION] Sending packet with "
               << routes.size()
               << " route(s)" << endl;

            std::vector<Packet *> packets;

            packets.push_back(pkt);

            for (size_t i = 1; i < routes.size(); i++) {
                packets.push_back(pkt->dup());
            }

            for (size_t i = 0; i < routes.size(); i++) {
                const auto& route = routes[i];
                Packet *outPkt = packets[i];

                EV << "[DODAG REPLICATION] TX copy " << i
                   << " firstSat = " << route.firstSat
                   << ", rootSat = " << route.lastSat
                   << ", dstGs = " << route.dstGs
                   << endl;

                routingModule->prepareSendPacket(
                    outPkt,
                    route.firstSat,
                    route.lastSat,
                    route.dstGs
                );

                routingModule->handlePacket(outPkt);

                send(outPkt, "lowerOut");
            }

            return;
        }
    }

    routingModule->prepareSendPacket(pkt, -1, -1, -1);
    routingModule->handlePacket(pkt);
    send(pkt, "lowerOut");
}

}
