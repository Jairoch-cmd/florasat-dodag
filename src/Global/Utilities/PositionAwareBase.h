#pragma once

namespace flora {
namespace core {

class PositionAwareBase {
  public:
    virtual ~PositionAwareBase() = default;

    [[nodiscard]] virtual double getLatitude() const = 0;
    [[nodiscard]] virtual double getLongitude() const = 0;
    [[nodiscard]] virtual double getAltitude() const = 0;  // Expected in kilometers.

    [[nodiscard]] double getDistance(const PositionAwareBase &other) const;
};

}  // namespace core
}  // namespace flora
