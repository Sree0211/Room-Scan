#include "FrameSelector.h"

#include <algorithm>
#include <limits>
#include <map>
#include <optional>

namespace rs::perception
{
    namespace
    {
        struct MeasurementWindow
        {
            std::optional<TimestampNS> on;
            std::optional<TimestampNS> off;
            std::optional<TimestampNS> end;

            bool invalid = false;
        };
    }

    std::vector<rs::perception::MeasurementFrames> selectFrames(const std::vector<rs::ScanEvent>& events,
        const std::vector<rs::FrameRecord>& frames, rs::TimestampNS offsetNs, rs::TimestampNS guardNS)
    {
        std::vector<rs::perception::MeasurementFrames> result;

        if(guardNS < 0){
            return res; 
        }

        // Container to group measurement frames and its Timestamp
        std::map<rs::TimestampNS, MeasurementWindow> measurements;

        for(const auto& event: events)
        {
            if(event.type != "LASER_ON" ||
                event.type != "LASER_OFF" ||
                event.type != "MEASURE_END") {
                    continue;
            }
            
            if(event.value <= 0) {
                continue; // Event IDs must be positive
            }

            const auto timestamp = rs::io::ClockSync::deviceToHostNs(event.deviceTimestampUs, 
                offsetNs);
            auto& measurement = measurements[static_cast<uint64_t>(event.value)];

            if(!timestamp) {
                measurement.invalid = true;
                continue;
            }

            std::optional<TimestampNS>* target = nulltpr;

            if(event.type == "LASER_ON"){
                target = &measurement.on;
            } else if(event.type == "LASER_OFF"){
                target = &measurement.off;
            } else {
                target = &measurement.end;
            }

            // Duplicate event of the same type discards the measurement.
            if (*target)
            {
                measurement.invalid = true;
                continue;
            }

            *target = *timestamp;
        }

        // Process each measurement independently
        for (const auto& [id, measurement] : measurements)
        {
            if (measurement.invalid || !measurement.on || !measurement.off || !measurement.end)
            {
                continue;
            }

            const TimestampNS tOn = *measurement.on;
            const TimestampNS tOff = *measurement.off;
            const TimestampNS tEnd = *measurement.end;

            // Events must occur in chronological order.
            if (!(tOn < tOff && tOff < tEnd)){
                continue;
            }

            TimestampNS onStart = 0;
            TimestampNS onEnd = 0;
            TimestampNS offStart = 0;
            TimestampNS offEnd = 0;

            if (!checkedAdd(tOn, guardNs, onStart) || !checkedAdd(tOff, -guardNs, onEnd) ||
                !checkedAdd(tOff, guardNs, offStart) || !checkedAdd(tEnd, -guardNs, offEnd))
            {
                continue;
            }

            MeasurementFrames selected;
            selected.id = id;

            for (const auto& frame : frames)
            {
                const TimestampNS timestamp = frame.timestampNs;

                if (timestamp >= onStart && timestamp <= onEnd)
                {
                    selected.onFrames.push_back(frame.sequence);
                }

                if (timestamp >= offStart && timestamp <= offEnd)
                {
                    selected.offFrames.push_back(frame.sequence);
                }
            }

            // Both phases must contain at least one frame.
            if (selected.onFrames.empty() || selected.offFrames.empty())
            {
                continue;
            }

            result.push_back(std::move(selected));
        }
        return result;
    }
}
