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
        EV_ERROR << "Routing module not available, dropping packet"
                 << endl;

        delete pkt;
        return;
    }

    auto dodagRouting =
        dynamic_cast<routing::Ter_Net_DODAGRouting *>(routingModule);

    /*
     * If DODAG routing is active, the terminal sends one copy
     * to every satellite currently visible from its position.
     *
     * The terminal does not select a Ground Station or a DODAG.
     * That decision will be performed by the first satellite
     * receiving each copy.
     */
    if (dodagRouting) {
        const auto& visibleSats =
            dodagRouting->getVisibleSatellites();

        if (visibleSats.empty()) {
            EV_WARN << "[DODAG REPLICATION] Terminal has no visible "
                    << "satellites. Dropping packet."
                    << endl;

            delete pkt;
            return;
        }

        EV << "[DODAG REPLICATION] Sending packet to "
           << visibleSats.size()
           << " visible satellite(s)"
           << endl;

        std::vector<Packet *> packets;
        packets.reserve(visibleSats.size());

        // Use the original packet for the first transmission.
        packets.push_back(pkt);

        // Create the remaining copies.
        for (size_t i = 1; i < visibleSats.size(); i++) {
            packets.push_back(pkt->dup());
        }

        for (size_t i = 0; i < visibleSats.size(); i++) {
            int firstSat = visibleSats[i];
            Packet *outPkt = packets[i];

            EV << "[DODAG REPLICATION] TX copy "
               << i
               << " toward visible satellite "
               << firstSat
               << ", dstSat = -1"
               << ", dstGs = -1"
               << endl;

            /*
             * firstSat identifies the satellite that must receive
             * this copy. The terminal deliberately leaves dstSat
             * and dstGs unassigned.
             */
            routingModule->prepareSendPacket(
                outPkt,
                firstSat,
                -1,
                -1
            );

            routingModule->handlePacket(outPkt);

            send(outPkt, "lowerOut");
        }

        return;
    }

    /*
     * Compatibility path for routing protocols other than DODAG.
     */
    routingModule->prepareSendPacket(pkt, -1, -1, -1);
    routingModule->handlePacket(pkt);
    send(pkt, "lowerOut");
}

}
