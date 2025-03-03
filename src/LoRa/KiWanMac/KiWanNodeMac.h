#ifndef KIWAN_NODE_MAC_H
#define KIWAN_NODE_MAC_H

#include <omnetpp.h>
#include "LoRa/MacBase.h"
#include "KiWanFrame_m.h"
#include "inet/linklayer/base/MacProtocolBase.h"
#include "inet/linklayer/common/MacAddress.h"
#include "inet/common/ModuleAccess.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "LoRa/LoRaRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/queueing/contract/IPacketQueue.h"
#include "inet/common/Protocol.h"

using namespace omnetpp;
using namespace inet;

namespace flora {

class KiWanNodeMac : public MacBase {
    public:

        virtual ~KiWanNodeMac();
        virtual void initialize(int stage) override;
        virtual void finish() override;
        virtual void configureNetworkInterface() override;

        virtual void handleSelfMessage(cMessage *msg) override;
        virtual void handleUpperMessage(cMessage *msg) override;
        virtual void handleLowerMessage(cMessage *msg) override;
        MacAddress getAddress();
    
    protected:
        enum KiWanNodeMacState {
            KIWAN_IDLE,         // Default idle state
            KIWAN_TRANSMIT,     // Sending data
        };
        KiWanNodeMacState currentState = KIWAN_IDLE;

        // FSM Events
        cMessage *eventScheduleTransmission = new cMessage("Schedule_Transmission");
        cMessage *eventTransmitData = new cMessage("Transmit_Data");
        cMessage *eventTransmitWindowEnd = new cMessage("TransmitWindowEnd");
        cMessage *eventStartTransmission = new cMessage("StartTransmission");

        // LoRa parameters
        int LoRaSF;
        int LoRaCR;
        double LoRaTP;
        double LoRaCF;
        int LoRaBW;

        // Mac parameters
        double ttwDuration; // Duration of transmission window
        double ttwIdle;     // Idle time between transmission windows
        double ttxStart;    // Time to start transmission
        double ttxIdle;     // Idle time between transmissions

        int Ntw;            // Number of transmission windows
        int Ntx;            // Number of transmissions per window

        int currentTwCount; // Current transmission window count
        int currentTxCount; // Current transmission count in the window

        MacAddress address;


        inet::physicallayer::IRadio *radio = nullptr;
        IRadio::TransmissionState transmissionState = IRadio::TRANSMISSION_STATE_UNDEFINED;

        // Essential helpers
        virtual void sendData();
        virtual void scheduleTransmission();
        virtual void startTransmissionWindow();
        virtual void handleTransmitWindowEnd();
        virtual void checkForWaitingData();

        virtual Packet *encapsulate(Packet *msg);

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

    private: 
        int packetID = 0;
        // Basic statistics
        int numTransmissions = 0;
        

}; // namespace flora

}
#endif
