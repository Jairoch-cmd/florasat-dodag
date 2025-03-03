#ifndef KIWAN_SATELLITE_MAC_H
#define KIWAN_SATELLITE_MAC_H

#include "KiWanFrame_m.h" 
#include "LoRa/MacBase.h"
#include "inet/linklayer/base/MacProtocolBase.h"
#include "inet/linklayer/common/MacAddress.h"
#include "inet/common/ModuleAccess.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"

namespace flora {

class KiWanSatelliteMac : public MacBase {
    public:
        virtual ~KiWanSatelliteMac();
        
        virtual void initialize(int stage) override;
        virtual void finish() override;
        virtual void configureNetworkInterface() override;

        virtual void handleSelfMessage(cMessage *msg) override;
        virtual void handleUpperMessage(cMessage *msg) override;
        virtual void handleLowerMessage(cMessage *msg) override;
    

        MacAddress getAddress() override;
    protected:
        // Basic state
        enum KiWanMacState {
            KIWAN_LISTEN,      // Default listening state
            KIWAN_RESPOND      // Sending response
        };
        KiWanMacState currentState = KIWAN_LISTEN;

        // FSM Events
        cMessage *eventStartListening = new cMessage("Start_Listen");

        MacAddress address;
        
        // LoRa parameters
        int LoRaSF;
        int LoRaCR;
        double LoRaTP;
        double LoRaCF;
        int LoRaBW;

        inet::physicallayer::IRadio *radio = nullptr;
        int outGate = -1;

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

    private:
        // Simple statistics
        int numProcessed = 0;
        int numCollisions = 0;    // Count of detected collisions

        // Core handlers following KiWAN protocol specification
        virtual void handleListenState(cMessage *msg);
        virtual void handleResponseState(cMessage *msg);

};

} // namespace flora

#endif