#include "PositionAwareBase.h"

#include <cmath>

namespace flora {
namespace core {

namespace {
constexpr double kEarthRadiusKm = 6371.0;
constexpr double kDegToRad = M_PI / 180.0;

struct CartesianCoordinate {
    double x;
    double y;
    double z;
};

[[nodiscard]] CartesianCoordinate toCartesian(double latitudeDeg, double longitudeDeg, double altitudeKm) {
    const double latitudeRad = latitudeDeg * kDegToRad;
    const double longitudeRad = longitudeDeg * kDegToRad;
    const double radius = kEarthRadiusKm + altitudeKm;

    const double cosLat = std::cos(latitudeRad);
    return {
        radius * cosLat * std::cos(longitudeRad),
        radius * cosLat * std::sin(longitudeRad),
        radius * std::sin(latitudeRad)};
}
}

double PositionAwareBase::getDistance(const PositionAwareBase &other) const {
    const auto first = toCartesian(getLatitude(), getLongitude(), getAltitude());
    const auto second = toCartesian(other.getLatitude(), other.getLongitude(), other.getAltitude());

    const double dx = first.x - second.x;
    const double dy = first.y - second.y;
    const double dz = first.z - second.z;

    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

}  // namespace core
}  // namespace flora
