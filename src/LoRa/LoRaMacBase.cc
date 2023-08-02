#include "LoRaMacBase.h"

namespace flora {

double LoRaMacBase::computeTimeOnAir(int packetLenBits, int SF, int BW, int CR) {
    int nPreamble = 8;
    int payloadBytes = (double) packetLenBits / 8.0;

    int payloadSymbNb = 8;
    payloadSymbNb += std::ceil((8*payloadBytes - 4*SF + 28 + 16 - 20*0) / (4*(SF-2*0))) * (CR + 4);
    if(payloadSymbNb < 8) payloadSymbNb = 8;

    double Tsym = pow(2, SF) / BW;
    double Tpreamble = (nPreamble + 4.25) * Tsym;
    double Theader = 0.5 * (8+payloadSymbNb) * Tsym;
    double Tpayload = 0.5 * (8+payloadSymbNb) * Tsym;

    return Tpreamble + Theader + Tpayload;
}

}
