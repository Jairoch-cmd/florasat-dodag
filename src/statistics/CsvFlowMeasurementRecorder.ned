// CsvFlowMeasurementRecorder.ned
// Author: Robin Ohs
// Version: 1.0

package florasat.statistics;

import inet.queueing.flow.FlowMeasurementRecorder;

simple CsvFlowMeasurementRecorder extends FlowMeasurementRecorder
{
    parameters:
        @class(CsvFlowMeasurementRecorder);
        string file_name;
}