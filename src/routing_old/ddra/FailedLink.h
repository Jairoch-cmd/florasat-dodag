/*
 * FailedLink.h
 *
 * Created on: Aug 16, 2023
 *     Author: Robin Ohs
 */

#ifndef __FLORA_ROUTING_DDRA_FAILEDLINK_H_
#define __FLORA_ROUTING_DDRA_FAILEDLINK_H_

namespace flora {
namespace routing {
namespace ddra {

struct FailedLink {
    int srcSat;
    int dstSat;
};

FailedLink createFailedLink(int srcSat, int dstSat);

}  // namespace ddra
}  // namespace routing
}  // namespace flora

#endif  // __FLORA_ROUTING_DDRA_FAILEDLINK_H_