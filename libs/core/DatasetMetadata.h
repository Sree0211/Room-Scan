#ifndef DATASETMETADATA_H
#define DATASETMETADATA_H

#include <cstdint>
#include <string>

namespace rs
{

    struct DatasetMetadata
    {
        int formatVersion = 1;

        int cameraWidth = 0;
        int cameraHeight = 0;
        float cameraFps = 0.0f;

        std::string calibrationFile;

        std::uint64_t frameCount = 0;
        std::uint64_t eventCount = 0;
    };
} // namespace rs

#endif