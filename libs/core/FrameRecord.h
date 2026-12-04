#ifndef FRAMERECORD_H
#define FRAMERECORD_H

#include "Timestamp.h"

#include <opencv2/core.hpp>
#include <cstdint>

namespace rs
{

    struct FrameRecord
    {
        std::uint64_t sequence = 0;
        TimestampNS timestampNs = 0;

        cv::Mat image;
    };

} // namespace rs

#endif