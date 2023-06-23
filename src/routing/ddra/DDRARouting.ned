package flora.routing.ddra;

simple DDRARouting
{
    parameters:
        @class(routing::ddra::DDRARouting);
        int queueThreshold;
        double timeSliceLength @unit(s);
}