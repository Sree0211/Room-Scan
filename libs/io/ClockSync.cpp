#include "ClockSync.h"

namespace rs::io
{
    std::optional<int64_t> ClockSync::estimateOffset(const std::vector<rs::ScanEvent>& events)
    {
        std::optional<int64_t> minOffset;

        for(const auto& e : events){
            if(e.type != "HEARTBEAT"){
                continue;
            }
            const int64_t offset = e.hostReceiptTimestampNs - (e.deviceUs * 1000);

            if(!minOffset || offset < *minOffset){
                minOffset = offset;
            }
        }

        return minOffset;
    }

    int64_t ClockSync::deviceToHostNs(int64_t deviceUs, int64_t offsetNs)
    {
        return (deviceUs * 1000) + offsetNs;
    }
}