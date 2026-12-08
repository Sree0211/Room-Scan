#ifndef SCANEVENT_H
#define SCANEVENT_H

#include <cstdint>
#include <string>

namespace rs
{
    // Esp32 event, host & device timestamps
    // we need to develop clock synchronization module to address the clock timings
    struct ScanEvent
    {
        std::uint64_t sequence = 0;             // Sequential event identifier
        std::int64_t deviceTimestampUs = 0;     // Esp32 clock in microseconds
        std::int64_t hostReceiptTimestampNs = 0;// Host time when the event was received
        std::string type;
        std::int64_t value = 0;                 // Simple numeric payload for initial protocol
    };

}


#endif