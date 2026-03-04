/*
 * TransmissionStatistics.cc
 *
 *  Created on: Feb 16, 2026
 *      Author: ylnner
 */



#include "TransmissionStatistics.h"

namespace statistics{

Define_Module(TransmissionStatistics);

TransmissionStatistics::TransmissionStatistics(){

}

TransmissionStatistics::~TransmissionStatistics(){
    fileStats.close();
}


void TransmissionStatistics::initialize(){
    // create folder structure
    std::string baseBath = "results/TransmissionStatistics";
    if (mkdir(baseBath.c_str(), 0777) && errno != EEXIST) {
        error("mkdir failed: %s", strerror(errno));
    }
    // INorad* noradModule;
    // noradModule = check_and_cast<INorad*>(getParentModule()->getSubmodule("NoradModule"));
    //Sat_Mob_NoradA* noradModule = check_and_cast<Sat_Mob_NoradA *>(getSystemModule()->getSubmodule("satellite", 0)->getSubmodule("NoradModule"));

    int stats_altitude = getSystemModule()->par("stats_altitude"); //default(600);
    int stats_raan = getSystemModule()->par("stats_raan");
    //std::string otherFileName = "_alt_" + std::to_string(noradModule->getAltitude()) + "_mnAnmy_" + std::to_string(noradModule->getMnAnomaly()) + "_raan_" + std::to_string(noradModule->getRaan());
    std::string otherFileName = "_alt_" + std::to_string(stats_altitude) + "_raan_" + std::to_string(stats_raan);

    std::string filenameStats = baseBath + otherFileName + ".csv";

    // write header for stats file
    std::ofstream fileStatsTmp;
    fileStatsTmp.open(filenameStats);


    signal_TranmissionStatisticsCorrect = cComponent::registerSignal("Sat_Dsl_Phy_TranmissionStatisticsCorrect");
    signal_TranmissionStatisticsIgnoring = cComponent::registerSignal("Sat_Dsl_Phy_TranmissionStatisticsIgnoring");

    //cModule *network = getParentModule(); // Obtiene la red principal
    getSystemModule()->subscribe(signal_TranmissionStatisticsCorrect, this);
    getSystemModule()->subscribe(signal_TranmissionStatisticsIgnoring, this);

    //fileStatsTmp << "pid,time,srcId,dstId,srcSat,dstSat,latDev,longDev,satId,elevSat,doppler";
    fileStatsTmp << "pid,time,srcId,dstId,srcSat,dstSat,latDev,longDev,loraTP,loraCF,loraSF,loraBW,loraCR,satId,elevSat,doppler,rcvOk";

    fileStatsTmp << "\n";
    fileStatsTmp.close();

    fileStats.open(filenameStats, std::ios_base::app);
}

void TransmissionStatistics::handleMessage(cMessage *msg){
    error("Unsupported");
}

void TransmissionStatistics::recordPacket(inet::Packet *packet){
    Enter_Method("recordPacket");

    auto routingTag      = packet->getTag<routing::CstRoutingTag>();
    auto transmissionTag = packet->getTag<statistics::CstTransmissionStatisticsTag>();

    EV << "TransmissionStatistics::recordPacket" <<endl;
    msgid_t pid = packet->getId();


    int srcSat = routingTag->getSrcSat();
    int dstSat = routingTag->getDstSat();

    int srcGsOrDev = routingTag->getSrcGsOrDev();
    int dstGsOrDev = routingTag->getDstGsOrDev();

    int srcId = routingTag->getSrcId();
    int dstId = routingTag->getDstId();

    double created  = packet->getTag<inet::CreationTimeTag>()->getCreationTime().dbl();
    double recorded = simTime().dbl();

    // write statistics
    // id
    fileStats << pid;
    fileStats << ", "<< core::roundTo(simTime().dbl(), 6);
    fileStats << ", "<< srcId;
    fileStats << ", "<< dstId;
    fileStats << "," << srcSat;
    fileStats << "," << dstSat;
    fileStats << "," << core::roundTo(transmissionTag->getLatDev(),6);
    fileStats << "," << core::roundTo(transmissionTag->getLongDev(),6);

    fileStats << "," << core::roundTo(transmissionTag->getLoraTP(),6);
    fileStats << "," << core::roundTo(transmissionTag->getLoraCF(),6);
    fileStats << "," << transmissionTag->getLoraSF();
    fileStats << "," << core::roundTo(transmissionTag->getLoraBW(),6);
    fileStats << "," << transmissionTag->getLoraCR();

    fileStats << "," << transmissionTag->getSatId();
    fileStats << "," << core::roundTo(transmissionTag->getElevSat(),6);
    fileStats << "," << core::roundTo(transmissionTag->getDoppler(),6);

    fileStats << "," << transmissionTag->getRcvOk();
    fileStats << "\n";


    // fileStatsTmp << "pid,time,srcId,dstId,srcSat,dstSat,latDev,loraTP,loraCF,loraSF,loraBW,loraCR,longDev,satId,elevSat,doppler,rcvOk";
    /*
        double loraTP    = 0;
        double loraCF   = 0;
        int loraSF      = 0;
        double loraBW   = 0;
        int loraCR      = 0;

        int rcvOk       = -1;
     * */
}


void TransmissionStatistics::receiveSignal(cComponent *source, simsignal_t signalID, cObject *obj, cObject *details){
    EV << "TransmissionStatistics::receiveSignal" <<endl;
    EV << "signalID: " << signalID <<endl;
    if(signalID == signal_TranmissionStatisticsCorrect || signalID == signal_TranmissionStatisticsIgnoring){
        // 1. OBTENER INFORMACIÓN DEL NODO EMISOR (La Radio que terminó de recibir)
        //cModule *node = findContainingNode(source);
        //if (!node) return;
        //sourceint nodeId = node->getId();
        EV << "source-getName: " << source->getName() <<endl;


        Packet *pkt = check_and_cast<Packet *>(obj);
        auto sequence   = dynamicPtrCast<const SequenceChunk>(pkt->peekData());
        int index = 0;
        for (const auto& chunk : sequence->getChunks()) {
            EV << "Chunk #" << index << ": " << chunk->getChunkType()
                    << " - length: " << chunk->getChunkLength() << endl;
            chunk->printToStream(EV, cLog::logLevel, 0);
            EV << "\n -"<<endl;
            index = index +1;
        }
        EV << "-------"<<endl;


        const auto& frame = pkt->peekAtFront<messages::LoRaPhyPreamble>();
        auto transmissionTag = pkt->addTagIfAbsent<statistics::CstTransmissionStatisticsTag>();
        transmissionTag->setLoraBW(frame->getBandwidth().get());
        transmissionTag->setLoraCF(frame->getCenterFrequency().get());
        transmissionTag->setLoraCR(frame->getCodeRendundance());
        transmissionTag->setLoraSF(frame->getSpreadFactor());
        transmissionTag->setLoraTP(frame->getPower().get());


        if(signalID == signal_TranmissionStatisticsCorrect){
            transmissionTag->setRcvOk(1);
        }else if(signalID == signal_TranmissionStatisticsIgnoring){
            transmissionTag->setRcvOk(0);
        }

        auto routingTag = pkt->addTagIfAbsent<routing::CstRoutingTag>();
        int srcId = routingTag->getSrcId();
        terminal::Ter *ter = check_and_cast<terminal::Ter *>(getSystemModule()->getSubmodule("terminal", srcId));

        satellite::Sat *sat = check_and_cast<satellite::Sat *>(source->getParentModule()->getParentModule());
        mobility::Sat_Mob_SatelliteMobility_Standalone *sat_mob = check_and_cast<mobility::Sat_Mob_SatelliteMobility_Standalone *>(sat->getSubmodule("mobility"));

        double terminalLatDeg = ter->getLatitude();
        double terminalLonDeg = ter->getLongitude();
        double terminalAltKm  = ter->getAltitude();

        double satelliteLatDeg = sat->getLatitude();
        double satelliteLonDeg = sat->getLongitude();
        double satelliteAltKm  = sat->getAltitude();

        cEcef terminalEcef(terminalLatDeg, terminalLonDeg, terminalAltKm);
        cEcef satelliteEcef(satelliteLatDeg, satelliteLonDeg, satelliteAltKm);

        // Compute relative position vector in ECEF coordinates (km)
        Coord relativePos(
            satelliteEcef.getX() - terminalEcef.getX(),
            satelliteEcef.getY() - terminalEcef.getY(),
            satelliteEcef.getZ() - terminalEcef.getZ()
        );
        double distance = relativePos.length();
        EV_DETAIL << "Relative position vector (km): " << relativePos << ", Distance: " << distance << " m" << endl;

        // rxVel is in m/s from ECEF, relativePos is in km, need consistent units
        // Convert rxVel to km/s for calculation
        Coord rxVel = sat_mob->getCurrentVelocityEcef();
        Coord rxVelKmPerS = rxVel / 1000.0;

        EV << "rxVel: " << rxVel.getX() << " - " << rxVel.getY() << " - " << rxVel.getZ() <<endl;

        double relativeVelAlongLOS = (relativePos.x * rxVelKmPerS.x + relativePos.y * rxVelKmPerS.y + relativePos.z * rxVelKmPerS.z) / distance;
        double radialVelocity = -relativeVelAlongLOS;  // km/s, positive if approaching (negated because relativePos points away from terminal)
        units::values::Hz originalFreq = Hz(868e6); //tag->getCenterFrequency();
        // Doppler shift: f_received = f_transmitted * (c + v_r) / c
        // where v_r is radial velocity (positive when approaching)
        double c = 299792.458; // Speed of light in km/s
        double dopplerShiftedFreqValue = originalFreq.get() * (c + radialVelocity) / c;
        double dopplerShift = dopplerShiftedFreqValue - originalFreq.get();



        int satIndex = sat->getId();

        transmissionTag->setSatId(satIndex);
        transmissionTag->setElevSat(sat->getElevation(*ter));
        transmissionTag->setDoppler(dopplerShift);

        recordPacket(pkt);

    }
}

}
