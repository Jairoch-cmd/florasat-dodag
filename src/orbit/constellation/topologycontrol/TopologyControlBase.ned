// TopologyControlBase.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.orbit.constellation.topologycontrol;

simple TopologyControlBase like ITopologyControl
{
    parameters:
        @class(TopologyControlBase);
        @display("i=block/network2");
        double update_interval @unit(s);
        string constellation_type @enum("Walker-Delta","Walker-Star");
        int plane_count;
        int sats_per_plane;
        int inter_plane_spacing;
        int isl_datarate @unit(bps);
        int gsl_datarate @unit(bps);
        double min_elevation_deg;
        int base_year;
        double base_day;
        bool validate_continuous_connectivity = default(false);
}