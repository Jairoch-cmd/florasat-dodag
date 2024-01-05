/*
 * FailedLink.cc
 *
 * Created on: Aug 16, 2023
 *     Author: Robin Ohs
 */

#include "FailedLink.h"

namespace flora {
namespace routing {
namespace ddra {

FailedLink createFailedLink(int srcSat, int dstSat) {
    auto fLink = FailedLink();
    fLink.srcSat = srcSat;
    fLink.dstSat = dstSat;
    return fLink;
}
}  // namespace ddra
}  // namespace routing
}  // namespace flora