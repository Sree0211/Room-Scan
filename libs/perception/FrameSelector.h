#ifndef FRAMESELECTOR_H
#define FRAMESELECTOR_H

#include "ScanEvent.h"
#include "FrameRecord.h"
#include "Timestamp.h"

#include <vector>

namespace rs::perception
{
    // Frame Selection:
    // The goal is to associate the captured camera frames when the laser measurement ON
    struct MeasurementFrames
    {
        std::uint64_t id = 0;
        std::vector<std::uint64_t> onFrames;
        std::vector<std::uint64_t> offFrames;
    };

    std::vector<MeasurementFrames> selectFrames(const std::vector<ScanEvent>& events,
        const std::vector<FrameRecord>& frames, TimestampNS offsetNs, TimestampNS guardNS);

}


#endif