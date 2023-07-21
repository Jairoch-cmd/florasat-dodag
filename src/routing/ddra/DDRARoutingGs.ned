package flora.routing.ddra;

import flora.routing.RoutingBaseGs;

simple DDRARoutingGs extends RoutingBaseGs
{
    parameters:
        @class(routing::ddra::DDRARoutingGs);
        double timeSliceLength @unit(s);
}