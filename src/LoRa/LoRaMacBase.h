#ifndef __LORAMACBASE_H
#define __LORAMACBASE_H

#include "inet/linklayer/base/MacProtocolBase.h"

namespace flora {

class LoRaMacBase : public inet::MacProtocolBase {
    public:
        virtual inet::MacAddress getAddress() = 0;

    protected:
        double computeTimeOnAir(int packetLenBits, int SF, int BW, int CR);
};

}

#endif // ifndef __LORAMACBASE_H
