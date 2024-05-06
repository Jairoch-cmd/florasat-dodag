// ConstellationCreator.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.orbit.constellation;

simple ConstellationCreator
{
    parameters:
        @class(ConstellationCreator);
        string constellation_type @enum("Walker-Delta","Walker-Star");
        string satelliteType = default("florasat.orbit.satellite.base.Satellite");
        double inclination;
        int plane_count;
        int sats_per_plane;
        int inter_plane_spacing;
        double altitude_km;

        int base_year;
        double base_day;

        double bstar = default(0.00042243);
        double drag = default(0.00001846);

        @display("i=misc/satellite2");
}
