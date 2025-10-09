#pragma once

#include <ostream>
#include <string>

#include <omnetpp.h>

#include "Constants.h"
#include "ISLDirection_m.h"

namespace flora {
namespace core {
namespace isldirection {

[[nodiscard]] ISLDirection getCounterDirection(ISLDirection direction);

[[nodiscard]] ISLDirection fromString(const std::string &value);

std::ostream &operator<<(std::ostream &stream, ISLDirection direction);

[[nodiscard]] std::string to_string(ISLDirection direction);

}  // namespace isldirection
}  // namespace core
}  // namespace flora
