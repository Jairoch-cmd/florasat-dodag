/*
 * SatelliteDataLinkLayer_DSL.cc
 *
 *  Created on: Nov 2, 2025
 *      Author: ylnner
 */

#include "SatelliteDataLinkLayer_DSL.h"

Define_Module(SatelliteDataLinkLayer_DSL);

void SatelliteDataLinkLayer_DSL::initialize()
{

    EV << "SatelliteDataLinkLayer_DSL initialized in module " << getFullPath() << endl;
}

void SatelliteDataLinkLayer_DSL::handleMessage(cMessage *msg)
{
    EV << "SatelliteDataLinkLayer_DSL received message: " << msg->getName()
       << " at module " << getFullPath() << endl;

    // Determinar por dónde llegó el mensaje
    if (msg->getArrivalGate()->isName("upperIn")) {
        EV << "Gate UpperIn"<<endl;
        // Enviar a lowerOut
        if (gate("lowerOut")->isConnected())
            send(msg, "lowerOut");
        else
            delete msg; // descarta si no hay conexión
    }
    else if (msg->getArrivalGate()->isName("lowerIn")) {
        // Enviar a upperOut
        EV << "Gate LowerIn"<<endl;
        sendToConnectedGate(msg, "groundLinkOut");

        if (gate("upperOut")->isConnected())
            send(msg, "upperOut");
        else
            delete msg; // descarta si no hay conexión
    }
    else {
        EV << "Message arrived on unknown gate, deleting it\n";
        delete msg;
    }
}

void SatelliteDataLinkLayer_DSL::sendToConnectedGate(cMessage *msg, const char *gateName)
{
    cModule *sat = getParentModule();

    int n = sat->gateSize(gateName); // Devuelve 1 si es single gate, >1 si es vector

    for (int i = 0; i < n; i++) {
        cGate *g = sat->gate(gateName, i);
        if (g->isConnected()) {
            send(msg->dup(), g);
            return;
        }
    }
    EV << "No connected gate..." <<endl;
}


