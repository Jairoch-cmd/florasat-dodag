#ifndef __DQNODEMAC_H
#define __DQNODEMAC_H

#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/common/FSMA.h"
#include "inet/queueing/contract/IPacketQueue.h"
#include "inet/common/Protocol.h"
#include "DQFrame_m.h"
#include "LoRa/LoRaMacBase.h"
#include "LoRa/LoRaRadio.h"

namespace flora {

class DQNodeMac : public LoRaMacBase {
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

//        cMessage *eventListenBeacon = new cMessage("Listen_Beacon");
//        cMessage *eventListenVCTS = new cMessage("Listen_VCTS");
//
//        cMessage *eventSleep = new cMessage("Sleep");
//
//        cMessage *eventSleepWrxEnd = new cMessage("Sleep_Wrx_End");
//        cMessage *eventSleepDrxEnd = new cMessage("Sleep_Drx_End");
//
//        cMessage *eventSleepRTSEnd = new cMessage("Sleep_RTS_End");
//        cMessage *eventSendRTS = new cMessage("Send_RTS");
//
//        cMessage *eventSleepDataEnd = new cMessage("Sleep_Data_End");
//        cMessage *eventSendData = new cMessage("Send_Data");
//
//        cMessage *eventReserve = new cMessage("Reserve");

        enum State {
            IDLE,
            RESERVING,
            TRANSMITTING_ARS,
            TRANSMITTING_DATA,
            LISTENING_FBP,
        };

        State state;

        MacAddress address;

        double propDelayARS;

        IRadio *radio = nullptr;
        IRadio::TransmissionState transmissionState = IRadio::TRANSMISSION_STATE_UNDEFINED;

        void reserveSlot();

        virtual Packet *encapsulate(Packet *msg);

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

        double computePropagationDelay(int packetLenBits, int SF);
};

} // namespace flora

#endif // ifndef __DQNODEMAC_H
