#ifndef DATASETV1_H
#define DATASETV1_H

#include "DatasetMetadata.h"
#include "FrameRecord.h"
#include "ScanEvent.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <map>

namespace rs::io
{

    class DatasetWriter
    {
    public:
        DatasetWriter() = default;
        ~DatasetWriter();

        DatasetWriter(const DatasetWriter&) = delete;
        DatasetWriter& operator=(const DatasetWriter&) = delete;

        bool open(const std::filesystem::path& directory, DatasetMetadata metadata, 
            std::string& errorMessage);
        
        bool writeFrame(const FrameRecord& frame, std::string& errorMessage);
        bool writeEvent(const ScanEvent& event, std::string& errorMessage);
        bool close(std::string& errorMessage);

    private:
        bool writeMetadata(std::string& errorMessage);

        std::filesystem::path m_directory;
        DatasetMetadata m_metadata;

        std::ofstream m_frameFile;
        std::ofstream m_eventFile;

        std::uint64_t m_lastFrameSequence = 0;
        std::uint64_t m_lastEventSequence = 0;

        bool m_isOpen = false;
    };

    class DatasetReader
    {
    public:
        bool open(const std::filesystem::path& directory, std::string& errorMessage);
        const DatasetMetadata& metadata() const;
        bool readFrame(std::uint64_t sequence, FrameRecord& frame, std::string& errorMessage) const;
        bool readEvents(std::vector<ScanEvent>& events, std::string& errorMessage) const;

    private:
        struct FrameIndexEntry
        {
            TimestampNS timestampNs = 0;
            std::string filename;
        };
        std::filesystem::path m_directory;
        DatasetMetadata m_metadata;
        bool m_isOpen = false;

        std::map<std::uint64_t, FrameIndexEntry> m_frameIndex;
    };
}


#endif