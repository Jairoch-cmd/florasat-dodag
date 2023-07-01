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

#include "inet/common/INETDefs.h"
#include "inet/physicallayer/wireless/common/contract/packetlevel/IRadio.h"
#include "inet/linklayer/contract/IMacProtocol.h"
#include "inet/linklayer/base/MacProtocolBase.h"
#include "inet/linklayer/common/InterfaceTag_m.h"
#include "inet/linklayer/common/MacAddressTag_m.h"
#include "inet/common/ModuleAccess.h"
#include "LoRaMacControlInfo_m.h"
#include "RESSIoTFrame_m.h"

#include <vector>

#if INET_VERSION < 0x0403 || ( INET_VERSION == 0x0403 && INET_PATCH_LEVEL == 0x00 )
#  error At least INET 4.3.1 is required. Please update your INET dependency and fully rebuild the project.
#endif

namespace flora {

    using namespace inet;
    using namespace inet::physicallayer;

    class RESSIoTSatelliteMac: public MacProtocolBase {
    public:

        virtual void initialize(int stage) override;
        virtual void finish() override;

        virtual void configureNetworkInterface() override;
        virtual void handleUpperMessage(cMessage *msg) override;
        virtual void handleLowerMessage(cMessage *msg) override;
        virtual void handleSelfMessage(cMessage *message) override;

        virtual MacAddress getAddress();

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

        std::vector<RESSIoTFrame> rtsFrames;

        int outGate = -1;
        MacAddress address;

        int satIndex;

        int beaconSF;
        int beaconCR = -1;
        double beaconTP;
        double beaconCF;
        double beaconBW;

        int beaconNumber = -1;
        int attemptedReceptionsPerSlot = 0;
        int successfulReceptionsPerSlot = 0;
        int belowSensitivityReceptions = 0;

        simtime_t beaconStart = -1;
        simtime_t beaconGuardTime = -1;
        simtime_t beaconReservedTime = -1;
        double beaconPeriodTime = -1;

        simtime_t maxToA = -1;
        simtime_t clockThreshold = -1;
        simtime_t classSslotTime = -1;

        IRadio *radio = nullptr;
        IRadio::TransmissionState transmissionState = IRadio::TRANSMISSION_STATE_UNDEFINED;

        const char *signalName;

        virtual void receiveSignal(cComponent *source, simsignal_t signalID, intval_t value, cObject *details) override;

        void sendBeacon();
        void sendVCTS();
    };
}

#endif /* LORA_RESSIOTSATELLITEMAC_H_ */
