#ifndef SCANRESULT_H
#define SCANRESULT_H

#include "io/DatasetV1.h"

namespace rs::pipeline
{
    struct ScanResult{
        FloorPlan plan;
        ScanReport report;

        ScanResult runScan(const Dataset& data, const CalibHandler& calib, 
            const ScanConfig& cfg);
    };
} // namepsace rs::pipeline

#endif