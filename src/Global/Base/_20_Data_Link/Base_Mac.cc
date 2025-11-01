#include "Base_Mac.h"

namespace mac {

double Base_Mac::computeTimeOnAir(int packetLenBits, int SF, int BW, int CR) {
    const int nPreamble = 8;
    const double payloadBytes = static_cast<double>(packetLenBits) / 8.0;

    int payloadSymbNb = 8;
    payloadSymbNb += std::ceil((8 * payloadBytes - 4 * SF + 28 + 16 - 20 * 0) / (4 * (SF - 2 * 0))) * (CR + 4);
    if (payloadSymbNb < 8)
        payloadSymbNb = 8;

    const double Tsym = std::pow(2, SF) / BW;
    const double Tpreamble = (nPreamble + 4.25) * Tsym;
    const double Theader = 0.5 * (8 + payloadSymbNb) * Tsym;
    const double Tpayload = 0.5 * (8 + payloadSymbNb) * Tsym;

    return Tpreamble + Theader + Tpayload;
}

}  // namespace mac
