#include "Global/Antenna/Mobility/TerminalSatelliteGeometry.h"

#include <cmath>

#include "Global/Utilities/libnorad/cEcef.h"
#include "inet/common/INETMath.h"

namespace antenna {
namespace mobility {

TerminalSatelliteAngles computeTerminalSatelliteElevationAzimuth(double terminalLatDeg, double terminalLonDeg, double terminalAltKm,
                                                                double satelliteLatDeg, double satelliteLonDeg, double satelliteAltKm)
{
    cEcef terminalEcef(terminalLatDeg, terminalLonDeg, terminalAltKm);
    cEcef satelliteEcef(satelliteLatDeg, satelliteLonDeg, satelliteAltKm);

    const double dx = (satelliteEcef.getX() - terminalEcef.getX()) / 1000.0;
    const double dy = (satelliteEcef.getY() - terminalEcef.getY()) / 1000.0;
    const double dz = (satelliteEcef.getZ() - terminalEcef.getZ()) / 1000.0;

    const double latRad = deg2rad(terminalLatDeg);
    const double lonRad = deg2rad(terminalLonDeg);
    const double sinLat = std::sin(latRad);
    const double cosLat = std::cos(latRad);
    const double sinLon = std::sin(lonRad);
    const double cosLon = std::cos(lonRad);

    const double east = -sinLon * dx + cosLon * dy;
    const double north = -sinLat * cosLon * dx - sinLat * sinLon * dy + cosLat * dz;
    const double up = cosLat * cosLon * dx + cosLat * sinLon * dy + sinLat * dz;
    const double horizontal = std::sqrt(east * east + north * north);

    const double elevationRad = std::atan2(up, horizontal);
    const double azimuthRad = std::atan2(east, north);

    return {
        rad2deg(elevationRad),
        rad2deg(azimuthRad),
        elevationRad,
        azimuthRad
    };
}

} // namespace mobility
} // namespace antenna
