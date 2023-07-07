#ifndef __RESSIOTNODEMAC_H
#define __RESSIOTNODEMAC_H

#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/linklayer/base/MacProtocolBase.h"
#include "inet/common/FSMA.h"
#include "inet/queueing/contract/IPacketQueue.h"
#include "LoRaMacControlInfo_m.h"
#include "RESSIoTFrame_m.h"
#include "inet/common/Protocol.h"
#include <list>
#include "LoRaMacFrame_m.h"

#include "LoRaRadio.h"

namespace flora {

class RESSIoTNodeMac : public MacProtocolBase {
    public:
        virtual ~RESSIoTNodeMac();

        virtual MacAddress getAddress();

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

        double propDelayRTS;
        double propDelayData;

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

        double computePropagationDelay(double packetLenBits, int SF);

    private:

        // Statistics
        long numRTSPacketsSent = 0;
};

} // namespace inet

#endif // ifndef __RESSIOTNODEMAC_H
