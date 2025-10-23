/*
 * MacProtocolType.h
 *
 *  Created on: Sep 1, 2025
 *      Author: root
 */

#ifndef LORA_MACPROTOCOLTYPE_H_
#define LORA_MACPROTOCOLTYPE_H_

#include <string>

enum MacProtocolType {
    LORAWAN,
    KMAC,
    UNKNOWN
};

inline MacProtocolType protocolFromString(const std::string& s) {
    if (s == "LORAWAN") return LORAWAN;
    if (s == "KMAC") return KMAC;
    return LORAWAN;
}



#endif /* LORA_MACPROTOCOLTYPE_H_ */
