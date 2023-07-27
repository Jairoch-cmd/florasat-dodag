//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

#ifndef LORA_RESSIOTSATELLITEMAC_H_
#define LORA_RESSIOTSATELLITEMAC_H_

#include <unordered_map>
#include <vector>

#include "inet/common/INETDefs.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/linklayer/base/MacProtocolBase.h"
#include "inet/linklayer/common/InterfaceTag_m.h"
#include "inet/linklayer/common/MacAddressTag_m.h"
#include "inet/common/ModuleAccess.h"
#include "RESSIoTFrame_m.h"
#include "LoRa/LoRaMacBase.h"

namespace flora {

class RESSIoTSatelliteMac: public LoRaMacBase {
    public:

        virtual ~RESSIoTSatelliteMac();
        virtual void initialize(int stage) override;
        virtual void finish() override;

        virtual void configureNetworkInterface() override;
        virtual void handleUpperMessage(cMessage *msg) override;
        virtual void handleLowerMessage(cMessage *msg) override;
        virtual void handleSelfMessage(cMessage *message) override;

        MacAddress getAddress() override;

    protected:

        // FSM Events
        cMessage *eventBroadcastBeacon = new cMessage("Broadcast_Beacon");
        cMessage *eventBroadcastVCTS = new cMessage("Broadcast_VCTS");
        cMessage *eventListenRTSEnd = new cMessage("Listen_RTS_End");
        cMessage *eventListenDataEnd = new cMessage("Listen_Data_End");
        cMessage *eventReceiveRTS = new cMessage("Receive_RTS");
        cMessage *eventReceiveData = new cMessage("Receive_Data");

        enum State {
            BROADCASTING,
            LISTENING,
        };

        State state;

        std::vector<int> rtsNodeIds;

        int outGate = -1;
        MacAddress address;

        double propDelayData;

        int LoRaSF;
        int LoRaCR = -1;
        double LoRaTP;
        double LoRaCF;
        double LoRaBW;

        inet::physicallayer::IRadio *radio = nullptr;

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

        void sendBeacon();
        void sendVCTS();
        void receiveRTS(cMessage *msg);

        double computePropagationDelay(int packetLenBits, int SF);

    private:

        // Statistics
        long numBeaconPacketsSent = 0;
        long numVCTSPacketsSent = 0;
        long numDataPacketsReceived = 0;
        std::unordered_map<int, long> numDataPacketsReceivedByNodeId;

        simsignal_t drxTimesSignal;
        simsignal_t vctsSizesSignal;
};

}

#endif /* LORA_RESSIOTSATELLITEMAC_H_ */
