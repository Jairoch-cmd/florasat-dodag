package flora.routing.ddra;

import flora.routing.RoutingBase;

simple DDRARouting like RoutingBase
{
    parameters:
        @class(routing::ddra::DDRARouting);
        int queueThreshold;
        double timeSliceLength @unit(s);
}