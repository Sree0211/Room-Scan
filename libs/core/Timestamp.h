#ifndef TIMESTAMP_H
#define TIMESTAMP_H

#include <cstdint>

namespace rs
{
    // Time in nano seconds
    using TimestampNS = std::int64_t;

    inline bool safeAdditionCheck(TimestampNS a, TimestampNS b, TimestampNS& res)
    {
        constexpr auto min = std::numeric_limits<TimestampNS>::min();
        constexpr auto max = std::numeric_limits<TimestampNS>::max();

        if (b > 0 && a > max - b)
        {
            return false;
        }

        if (b < 0 && a < min - b)
        {
            return false;
        }
        
        result = a + b;
        return true;
    }

} // namespace rs

#endif