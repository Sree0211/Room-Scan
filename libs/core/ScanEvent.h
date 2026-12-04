#ifndef SCANEVENT_H
#define SCANEVENT_H

#include <cstdint>
#include <string>

namespace rs
{
    // Esp32 event and host & device timestamps
    // we need to develop clock synchronization module to address the clock timings
    struct ScanEvent
    {
        std::uint64_t sequence = 0;

        // Esp32 clock in microseconds
        std::int64_t deviceTimestampUs = 0;

        // Host time when the event was received
        std::int64_t hostReceiptTimestampsNs = 0;

        std::string type;

        // Simple numeric payload for the initial protocol
        std::int64_t value = 0;
    };

}


#endif