#ifndef CLOCKSYNC_H
#define CLOCKSYNC_H

#include <vector>
#include <optional>

#include "ScanEvent.h"
#include "Timestamp.h"

namespace rs::io
{

class ClockSync
{
public:
    static std::optional<int64_t> estimateOffset(const std::vector<ScanEvent>& events);
    static int64_t deviceToHostNs(int64_t deviceUs, int64_t offsetNs);
    static TimestampNS hostToDeviceNs(int64_t deviceUs, TimestampNS offsetNs);
};

}

#endif