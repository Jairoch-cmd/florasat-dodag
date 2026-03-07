#ifndef TERMINALSATELLITEGEOMETRY_H_
#define TERMINALSATELLITEGEOMETRY_H_

namespace antenna {
namespace mobility {

struct TerminalSatelliteAngles
{
    double elevationDeg;
    double azimuthDeg;
    double elevationRad;
    double azimuthRad;
};

TerminalSatelliteAngles computeTerminalSatelliteElevationAzimuth(double terminalLatDeg, double terminalLonDeg, double terminalAltKm,
                                                                double satelliteLatDeg, double satelliteLonDeg, double satelliteAltKm);

} // namespace mobility
} // namespace antenna

#endif // TERMINALSATELLITEGEOMETRY_H_
