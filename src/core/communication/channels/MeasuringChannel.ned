// MeasuringChannel.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.core.communication.channels;

//
// This channels adds support for flow measurements like transmission and propagation delay on a per packet base.
//
channel MeasuringChannel extends ned.DatarateChannel
{
    @class(MeasuringChannel);
}
