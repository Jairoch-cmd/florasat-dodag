#ifndef FLORA_BASE_MAC_H_
#define FLORA_BASE_MAC_H_

#include "inet/linklayer/base/MacProtocolBase.h"

namespace mac {

class Base_Mac : public inet::MacProtocolBase {
public:
    virtual inet::MacAddress getAddress() = 0;

protected:
    double computeTimeOnAir(int packetLenBits, int SF, int BW, int CR);
};

} // namespace mac

#endif  // FLORA_BASE_MAC_H_
