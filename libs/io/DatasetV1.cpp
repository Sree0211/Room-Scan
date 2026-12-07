#include "DatasetV1.h"

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>

#include <charconv>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace
{
    std::string frameFilename(std::uint64_t sequence)
    {
        std::ostringstream stream;

        stream << "frame_"
               << std::setw(6)
               << std::setfill('0')
               << sequence
               << ".png";

        return stream.str();
    }

    bool isValidEventType(const std::string& type)
    {
        if (type.empty())
        {
            return false;
        }

        for (const char character : type)
        {
            const bool valid =
                (character >= 'A' && character <= 'Z') ||
                (character >= '0' && character <= '9') ||
                character == '_';

            if (!valid)
            {
                return false;
            }
        }

        return true;
    }

    template<typename T>
    bool parseInteger(const std::string& text, T& value)
    {
        if (text.empty())
        {
            return false;
        }

        const char* begin = text.data();
        const char* end = begin + text.size();

        const auto result = std::from_chars(begin, end, value);

        return result.ec == std::errc{} && result.ptr == end;
    }
}

namespace rs::io
{
    DatasetWriter::~DatasetWriter()
    {
        if (m_isOpen)
        {
            std::string ignored;
            close(ignored);
        }
    }

    bool DatasetWriter::open(
        const std::filesystem::path& directory,
        DatasetMetadata metadata,
        std::string& errorMessage)
    {
        if (m_isOpen)
        {
            errorMessage = "Dataset writer is already open.";
            return false;
        }

        if (metadata.formatVersion != 1)
        {
            errorMessage = "Only dataset format version 1 is supported.";
            return false;
        }

        if (metadata.cameraWidth < 0 || metadata.cameraHeight < 0 ||
            metadata.cameraFps < 0.0f)
        {
            errorMessage = "Invalid camera metadata.";
            return false;
        }

        try
        {
            m_directory = directory;

            // Do not silently overwrite an existing dataset.
            if (std::filesystem::exists(m_directory / "metadata.yaml") ||
                std::filesystem::exists(m_directory / "frames" / "frames.csv") ||
                std::filesystem::exists(m_directory / "events" / "events.csv"))
            {
                errorMessage = "Dataset already exists. Choose a new output directory.";
                return false;
            }

            std::filesystem::create_directories(m_directory / "frames");
            std::filesystem::create_directories(m_directory / "events");

            m_metadata = std::move(metadata);

            const auto framePath =
                m_directory / "frames" / "frames.csv";

            const auto eventPath =
                m_directory / "events" / "events.csv";

            m_frameFile.open(framePath);
            if (!m_frameFile.is_open())
            {
                errorMessage = "Could not open frame index: " + framePath.string();
                return false;
            }

            m_eventFile.open(eventPath);
            if (!m_eventFile.is_open())
            {
                errorMessage = "Could not open event file: " + eventPath.string();

                m_frameFile.close();
                return false;
            }

            m_frameFile << "sequence,timestamp_ns,filename\n";
            m_eventFile
                << "sequence,device_timestamp_us,"
                << "host_receipt_timestamp_ns,type,value\n";

            if (!m_frameFile.good() || !m_eventFile.good())
            {
                errorMessage = "Failed to write dataset CSV headers.";

                m_frameFile.close();
                m_eventFile.close();
                return false;
            }

            m_lastFrameSequence = 0;
            m_lastEventSequence = 0;

            m_metadata.frameCount = 0;
            m_metadata.eventCount = 0;

            m_isOpen = true;
            return true;
        }
        catch (const std::exception& exception)
        {
            errorMessage = exception.what();

            m_frameFile.close();
            m_eventFile.close();

            return false;
        }
    }

    bool DatasetWriter::writeFrame(
        const FrameRecord& frame,
        std::string& errorMessage)
    {
        if (!m_isOpen)
        {
            errorMessage = "Dataset writer is not open.";
            return false;
        }

        if (frame.image.empty())
        {
            errorMessage = "Cannot write an empty frame.";
            return false;
        }

        if (frame.sequence == 0 ||
            frame.sequence <= m_lastFrameSequence)
        {
            errorMessage = "Frame sequence numbers must be positive and increasing.";
            return false;
        }

        if (frame.timestampNs < 0)
        {
            errorMessage = "Frame timestamp cannot be negative.";
            return false;
        }

        if (m_metadata.cameraWidth != 0 &&
            frame.image.cols != m_metadata.cameraWidth)
        {
            errorMessage = "Frame width does not match dataset metadata.";
            return false;
        }

        if (m_metadata.cameraHeight != 0 &&
            frame.image.rows != m_metadata.cameraHeight)
        {
            errorMessage = "Frame height does not match dataset metadata.";
            return false;
        }

        const std::string filename = frameFilename(frame.sequence);
        const auto imagePath = m_directory / "frames" / filename;

        try
        {
            if (!cv::imwrite(imagePath.string(), frame.image))
            {
                errorMessage = "Could not write frame: " + imagePath.string();
                return false;
            }

            m_frameFile
                << frame.sequence << ','
                << frame.timestampNs << ','
                << filename << '\n';

            if (!m_frameFile.good())
            {
                errorMessage = "Failed while writing frame index.";

                std::error_code ignored;
                std::filesystem::remove(imagePath, ignored);

                return false;
            }

            if (m_metadata.cameraWidth == 0)
            {
                m_metadata.cameraWidth = frame.image.cols;
            }

            if (m_metadata.cameraHeight == 0)
            {
                m_metadata.cameraHeight = frame.image.rows;
            }

            m_lastFrameSequence = frame.sequence;
            ++m_metadata.frameCount;

            return true;
        }
        catch (const cv::Exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
        catch (const std::exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
    }

    bool DatasetWriter::writeEvent(
        const ScanEvent& event,
        std::string& errorMessage)
    {
        if (!m_isOpen)
        {
            errorMessage = "Dataset writer is not open.";
            return false;
        }

        if (event.sequence == 0 ||
            event.sequence <= m_lastEventSequence)
        {
            errorMessage = "Event sequence numbers must be positive and increasing.";
            return false;
        }

        if (event.deviceTimestampUs < 0 ||
            event.hostReceiptTimestampNs < 0)
        {
            errorMessage = "Event timestamps cannot be negative.";
            return false;
        }

        if (!isValidEventType(event.type))
        {
            errorMessage = "Invalid event type.";
            return false;
        }

        m_eventFile
            << event.sequence << ','
            << event.deviceTimestampUs << ','
            << event.hostReceiptTimestampNs << ','
            << event.type << ','
            << event.value << '\n';

        if (!m_eventFile.good())
        {
            errorMessage = "Failed while writing event.";
            return false;
        }

        m_lastEventSequence = event.sequence;
        ++m_metadata.eventCount;

        return true;
    }

    bool DatasetWriter::close(std::string& errorMessage)
    {
        if (!m_isOpen)
        {
            return true;
        }

        m_frameFile.flush();
        m_eventFile.flush();

        const bool writeSucceeded =
            m_frameFile.good() && m_eventFile.good();

        m_frameFile.close();
        m_eventFile.close();

        const bool closeSucceeded =
            !m_frameFile.fail() && !m_eventFile.fail();

        m_isOpen = false;

        if (!writeSucceeded || !closeSucceeded)
        {
            errorMessage = "Failed to flush or close dataset CSV files.";
            return false;
        }

        return writeMetadata(errorMessage);
    }

    bool DatasetWriter::writeMetadata(std::string& errorMessage)
    {
        try
        {
            const auto metadataPath = m_directory / "metadata.yaml";

            cv::FileStorage storage(
                metadataPath.string(),
                cv::FileStorage::WRITE);

            if (!storage.isOpened())
            {
                errorMessage = "Could not open metadata file: " +
                    metadataPath.string();

                return false;
            }

            storage << "format_version" << m_metadata.formatVersion;
            storage << "camera_width" << m_metadata.cameraWidth;
            storage << "camera_height" << m_metadata.cameraHeight;
            storage << "camera_fps" << m_metadata.cameraFps;
            storage << "calibration_file" << m_metadata.calibrationFile;
            storage << "frame_count"
                    << static_cast<double>(m_metadata.frameCount);
            storage << "event_count"
                    << static_cast<double>(m_metadata.eventCount);

            storage.release();
            return true;
        }
        catch (const std::exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
    }

    bool DatasetReader::open(
        const std::filesystem::path& directory,
        std::string& errorMessage)
    {
        m_isOpen = false;
        m_frameIndex.clear();

        const auto metadataPath = directory / "metadata.yaml";

        try
        {
            cv::FileStorage storage(
                metadataPath.string(),
                cv::FileStorage::READ);

            if (!storage.isOpened())
            {
                errorMessage = "Could not open dataset metadata: " +
                    metadataPath.string();

                return false;
            }

            storage["format_version"] >> m_metadata.formatVersion;
            storage["camera_width"] >> m_metadata.cameraWidth;
            storage["camera_height"] >> m_metadata.cameraHeight;
            storage["camera_fps"] >> m_metadata.cameraFps;
            storage["calibration_file"] >> m_metadata.calibrationFile;

            double frameCount = 0.0;
            double eventCount = 0.0;

            storage["frame_count"] >> frameCount;
            storage["event_count"] >> eventCount;

            storage.release();

            if (m_metadata.formatVersion != 1 ||
                m_metadata.cameraWidth < 0 ||
                m_metadata.cameraHeight < 0 ||
                frameCount < 0.0 ||
                eventCount < 0.0)
            {
                errorMessage = "Invalid or unsupported dataset metadata.";
                return false;
            }

            m_metadata.frameCount =
                static_cast<std::uint64_t>(frameCount);

            m_metadata.eventCount =
                static_cast<std::uint64_t>(eventCount);

            m_directory = directory;

            const auto frameIndexPath =
                m_directory / "frames" / "frames.csv";

            std::ifstream frameFile(frameIndexPath);

            if (!frameFile.is_open())
            {
                errorMessage = "Could not open frame index: " +
                    frameIndexPath.string();

                return false;
            }

            std::string line;

            if (!std::getline(frameFile, line) ||
                line != "sequence,timestamp_ns,filename")
            {
                errorMessage = "Invalid frame CSV header.";
                return false;
            }

            while (std::getline(frameFile, line))
            {
                std::istringstream stream(line);

                std::string sequenceField;
                std::string timestampField;
                std::string filename;

                if (!std::getline(stream, sequenceField, ',') ||
                    !std::getline(stream, timestampField, ',') ||
                    !std::getline(stream, filename))
                {
                    errorMessage = "Invalid frame CSV row.";
                    return false;
                }

                std::uint64_t sequence = 0;
                std::int64_t timestamp = 0;

                if (!parseInteger(sequenceField, sequence) ||
                    !parseInteger(timestampField, timestamp) ||
                    sequence == 0 ||
                    timestamp < 0 ||
                    filename.empty() ||
                    filename.find('/') != std::string::npos ||
                    filename.find('\\') != std::string::npos)
                {
                    errorMessage = "Invalid frame index values.";
                    return false;
                }

                if (!m_frameIndex.emplace(
                        sequence,
                        FrameIndexEntry{timestamp, filename}).second)
                {
                    errorMessage = "Duplicate frame sequence in frame index.";
                    return false;
                }
            }

            if (m_frameIndex.size() != m_metadata.frameCount)
            {
                errorMessage = "Frame index count does not match metadata.";
                return false;
            }

            m_isOpen = true;
            return true;
        }
        catch (const std::exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
    }

    const DatasetMetadata& DatasetReader::metadata() const
    {
        return m_metadata;
    }

    bool DatasetReader::readFrame(
        std::uint64_t sequence,
        FrameRecord& frame,
        std::string& errorMessage) const
    {
        if (!m_isOpen)
        {
            errorMessage = "Dataset reader is not open.";
            return false;
        }

        const auto iterator = m_frameIndex.find(sequence);

        if (iterator == m_frameIndex.end())
        {
            errorMessage = "Frame sequence does not exist in this dataset.";
            return false;
        }

        const auto imagePath =
            m_directory / "frames" / iterator->second.filename;

        cv::Mat image = cv::imread(
            imagePath.string(),
            cv::IMREAD_COLOR);

        if (image.empty())
        {
            errorMessage = "Could not read frame: " + imagePath.string();
            return false;
        }

        frame.sequence = sequence;
        frame.timestampNs = iterator->second.timestampNs;
        frame.image = std::move(image);

        return true;
    }

    bool DatasetReader::readEvents(
        std::vector<ScanEvent>& events,
        std::string& errorMessage) const
    {
        if (!m_isOpen)
        {
            errorMessage = "Dataset reader is not open.";
            return false;
        }

        const auto eventPath =
            m_directory / "events" / "events.csv";

        std::ifstream file(eventPath);

        if (!file.is_open())
        {
            errorMessage = "Could not open event file: " +
                eventPath.string();

            return false;
        }

        std::string line;

        if (!std::getline(file, line) ||
            line != "sequence,device_timestamp_us,"
                    "host_receipt_timestamp_ns,type,value")
        {
            errorMessage = "Invalid event CSV header.";
            return false;
        }

        std::vector<ScanEvent> loadedEvents;

        while (std::getline(file, line))
        {
            std::istringstream stream(line);

            std::string sequenceField;
            std::string deviceTimestampField;
            std::string hostTimestampField;
            std::string type;
            std::string valueField;

            if (!std::getline(stream, sequenceField, ',') ||
                !std::getline(stream, deviceTimestampField, ',') ||
                !std::getline(stream, hostTimestampField, ',') ||
                !std::getline(stream, type, ',') ||
                !std::getline(stream, valueField))
            {
                errorMessage = "Invalid event CSV row.";
                return false;
            }

            ScanEvent event;

            if (!parseInteger(sequenceField, event.sequence) ||
                !parseInteger(deviceTimestampField, event.deviceTimestampUs) ||
                !parseInteger(hostTimestampField, event.hostReceiptTimestampNs) ||
                !parseInteger(valueField, event.value) ||
                event.sequence == 0 ||
                event.deviceTimestampUs < 0 ||
                event.hostReceiptTimestampNs < 0 ||
                !isValidEventType(type))
            {
                errorMessage = "Invalid event CSV values.";
                return false;
            }

            event.type = std::move(type);
            loadedEvents.push_back(std::move(event));
        }

        if (loadedEvents.size() != m_metadata.eventCount)
        {
            errorMessage = "Event count does not match dataset metadata.";
            return false;
        }

        events = std::move(loadedEvents);
        return true;
    }
}