#ifndef __MACBASE_H
#define __MACBASE_H

#include "inet/linklayer/base/MacProtocolBase.h"

namespace flora {

class MacBase : public inet::MacProtocolBase {
    public:
        virtual inet::MacAddress getAddress() = 0;

    protected:
        double computeTimeOnAir(int packetLenBits, int SF, int BW, int CR);
};

}

#endif // ifndef __MACBASE_H
