package flora.topologycontrol;

simple TopologyControlBase
{
    parameters:
        @class(topologycontrol::TopologyControlBase);
        double updateInterval @unit(s) = default(1s);

        // must be delta or star
        string walkerType @enum("STAR","DELTA");
        int planeCount;
        int interPlaneSpacing;

        // ISL SETTINGS
        bool interPlaneIslDisabled = default(false);
        double islDelay = default(0.0000033356); // speed of light (s/km)
        double islDatarate = default(2500000000); // 2.5 GBit/s

        // GROUNDLINK SETTINGS
        double groundlinkDelay = default(0.0000033356); // speed of light (s/km)
        double groundlinkDatarate = default(10000000); // 10 MBit/s
        double minimumElevation = default(10.0);        
        int numGroundLinks = default(40);
}