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

#ifndef LORA_DQSATELLITEMAC_H_
#define LORA_DQSATELLITEMAC_H_

#include <unordered_map>

#include "LoRa/MacBase.h"
#include "inet/common/INETDefs.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/linklayer/base/MacProtocolBase.h"
#include "inet/linklayer/common/InterfaceTag_m.h"
#include "inet/linklayer/common/MacAddressTag_m.h"
#include "inet/common/ModuleAccess.h"
#include "DQFrame_m.h"

namespace flora {

class DQSatelliteMac: public MacBase {
    public:

        virtual ~DQSatelliteMac();
        virtual void initialize(int stage) override;
        virtual void finish() override;
        virtual void configureNetworkInterface() override;

        virtual void handleUpperMessage(cMessage *msg) override;
        virtual void handleLowerMessage(cMessage *msg) override;
        virtual void handleSelfMessage(cMessage *message) override;

        MacAddress getAddress() override;

    protected:

        // FSM Events
        cMessage *eventListenARSStart = new cMessage("Listen_ARS_Start");
        cMessage *eventListenARSEnd = new cMessage("Listen_ARS_End");
        cMessage *eventARSSuccess = new cMessage("ARS_Success");
        cMessage *eventARSCollision = new cMessage("ARS_Collision");

        cMessage *eventListenDataStart = new cMessage("Listen_Data_Start");
        cMessage *eventListenDataEnd = new cMessage("Listen_Data_End");

        cMessage *eventBroadcastFBP = new cMessage("Broadcast_FBP");

        MacAddress address;

        int outGate = -1;

        enum State {
            LISTENING_ARS,
            LISTENING_DATA,
            BROADCASTING_FBP,
        };

        State state;

        int dtqLen = 0;
        int crqLen = 0;

        Ptr<DQFrame> currentFBP;

        simtime_t listenARSStartTime;

        double arsTimeSlot;
        double dataTimeSlot;
        double fbpTimeSlot;

        int fbpPacketLenBits;

        int LoRaSF;
        int LoRaCR;
        double LoRaTP;
        double LoRaCF;
        int LoRaBW;

        inet::physicallayer::IRadio *radio = nullptr;

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

    private:

        // Statistics
        long numFBPPacketsSent = 0;
        long numDataPacketsReceived = 0;
        double totalPacketDelay = 0.0;
        std::unordered_map<std::string, long> numDataPacketsReceivedByNodeId;
        std::vector<int> dtqLengths;
        std::vector<int> crqLengths;
};

}

#endif /* LORA_DQSATELLITEMAC_H_ */
