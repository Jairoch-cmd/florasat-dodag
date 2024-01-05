package flora.routing_old.ddra;

import flora.routing_old.RoutingBase;

simple DDRARouting extends RoutingBase
{
    parameters:
        @class(routing::ddra::DDRARouting);
        int queueThreshold;
}