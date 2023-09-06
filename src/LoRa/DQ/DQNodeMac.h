#ifndef __DQNODEMAC_H
#define __DQNODEMAC_H

#include <vector>

#include "LoRa/MacBase.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/common/FSMA.h"
#include "inet/queueing/contract/IPacketQueue.h"
#include "inet/common/Protocol.h"
#include "DQFrame_m.h"
#include "LoRa/LoRaRadio.h"

namespace flora {

class DQNodeMac : public MacBase {
    public:

        virtual ~DQNodeMac();
        virtual void initialize(int stage) override;
        virtual void finish() override;
        virtual void configureNetworkInterface() override;

        virtual void handleSelfMessage(cMessage *msg) override;
        virtual void handleUpperMessage(cMessage *msg) override;
        virtual void handleLowerMessage(cMessage *msg) override;

        MacAddress getAddress();

    protected:

        // FSM Events
        cMessage *eventFrameStart = new cMessage("Frame_Start");
        cMessage *eventReserveSlot = new cMessage("Reserve_Slot");
        cMessage *eventTransmitARS = new cMessage("Transmit_ARS");

        cMessage *eventTransmitData = new cMessage("Transmit_Data");
        cMessage *eventTransmitDataEnd = new cMessage("Transmit_Data_End");

        cMessage *eventListenFBP = new cMessage("Transmit_FBP");

        enum State {
            IDLE,
            RESERVING,
            TRANSMITTING_ARS,
            TRANSMITTING_DATA,
            LISTENING_FBP,
        };

        State state;

        int contentionSlot = -1;

        int dtqLen = 0;
//        int dtqPos = -1;
        std::vector<int> dtqPoss;

        int crqLen = 0;
        int crqPos = -1;

        MacAddress address;

        double arsTimeSlot;
        double dataTimeSlot;
        double fbpTimeSlot;

        int LoRaSF;
        int LoRaCR;
        double LoRaTP;
        double LoRaCF;
        int LoRaBW;

        IRadio *radio = nullptr;
        IRadio::TransmissionState transmissionState = IRadio::TRANSMISSION_STATE_UNDEFINED;

        void reserveSlot();

        virtual Packet *encapsulate(Packet *msg);

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

        double computePropagationDelay();

    private:

        // Statistics
        long numARSPacketsSent = 0;
        int contentionSlotNumbers[5] = {0, 0, 0, 0, 0};
        long dataPacketsSent = 0;
        std::vector<int> oldDTQ;
};

} // namespace flora

#endif // ifndef __DQNODEMAC_H
