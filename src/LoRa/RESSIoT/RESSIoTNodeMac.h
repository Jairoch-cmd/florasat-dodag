#ifndef __RESSIOTNODEMAC_H
#define __RESSIOTNODEMAC_H

#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/common/FSMA.h"
#include "inet/queueing/contract/IPacketQueue.h"
#include "inet/common/Protocol.h"
#include "RESSIoTFrame_m.h"
#include "LoRa/LoRaMacBase.h"
#include "LoRa/LoRaRadio.h"

namespace flora {

class RESSIoTNodeMac : public LoRaMacBase {
    public:
        virtual ~RESSIoTNodeMac();

        MacAddress getAddress();

    protected:
        // FSM Events
        cMessage *eventListenBeacon = new cMessage("Listen_Beacon");
        cMessage *eventListenVCTS = new cMessage("Listen_VCTS");

        cMessage *eventSleep = new cMessage("Sleep");

        cMessage *eventSleepWrxEnd = new cMessage("Sleep_Wrx_End");
        cMessage *eventSleepDrxEnd = new cMessage("Sleep_Drx_End");

        cMessage *eventSleepRTSEnd = new cMessage("Sleep_RTS_End");
        cMessage *eventSendRTS = new cMessage("Send_RTS");

        cMessage *eventSleepDataEnd = new cMessage("Sleep_Data_End");
        cMessage *eventSendData = new cMessage("Send_Data");

        cMessage *eventReserve = new cMessage("Reserve");

        enum State {
            LISTENING,
            RESERVING,
            SLEEPING,
            TRANSMITTING,
        };

        State state;

        MacAddress address;
        MacAddress satelliteAddr;

        double dataTimeSlot;
        double rtsTimeSlot;

        int LoRaSF;
        int LoRaCR;
        double LoRaTP;
        double LoRaCF;
        int LoRaBW;

        IRadio *radio = nullptr;
        IRadio::TransmissionState transmissionState = IRadio::TRANSMISSION_STATE_UNDEFINED;

        virtual void initialize(int stage) override;
        virtual void finish() override;
        virtual void configureNetworkInterface() override;

        virtual void handleSelfMessage(cMessage *msg) override;
        virtual void handleUpperMessage(cMessage *msg) override;
        virtual void handleLowerMessage(cMessage *msg) override;

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

        void sendRTS();
        void sendData();
        void receiveBeacon(cMessage *msg);
        void receiveVCTS(cMessage *msg);
        void reserve();

        virtual Packet *encapsulate(Packet *msg);

    private:
        // Statistics
        long numRTSPacketsSent = 0;
        simsignal_t dataPacketDelaySignal;

};

} // namespace flora

#endif // ifndef __RESSIOTNODEMAC_H
