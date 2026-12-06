#include "DatasetV1.h"

#include <opencv2/imgcodecs.hpp>

#include <iomanip>
#include <sstream>
#include <utility>

namespace 
{
    std::string frameFilename (std::uint64_t sequence)
    {
        std::ostringstream stream;

        stream << "frame_" << std::setw(6) << std::setfill('0')
            << sequence << ".png";

        return stream.str();
    }

    bool isValidEventType(const std::string& type)
    {
        return !type.empty()
            && type.find(',') == std::string::npos
            && type.find('\n') == std::string::npos
            && type.find('\r') == std::string::npos;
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

    bool DatasetWriter::open(const std::filesystem::path& directory, DatasetMetadata metadata, std::string& errorMessage)
    {
        if (m_isOpen)
        {
            errorMessage = "Dataset writer is already open.";
            return false;
        }

        try
        {
            m_directory = directory;
            m_metadata = std::move(metadata);

            std::filesystem::create_directories(m_directory / "frames");
            std::filesystem::create_directories(m_directory / "events");

            const auto eventPath = m_directory / "events" / "events.csv";

            m_eventFile.open(eventPath);

            if (!m_eventFile.is_open())
            {
                errorMessage = "Could not open event file: " + eventPath.string();

                return false;
            }

            m_eventFile << "sequence,device_timestamp_us," << "host_receipt_timestamp_ns,type,value\n";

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
            return false;
        }
    }

    bool DatasetWriter::writeFrame(const FrameRecord& frame, std::string& errorMessage)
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

        if (frame.sequence == 0 || frame.sequence <= m_lastFrameSequence)
        {
            errorMessage = "Frame sequence numbers must be positive and increasing.";

            return false;
        }

        if (m_metadata.cameraWidth != 0
            && frame.image.cols != m_metadata.cameraWidth)
        {
            errorMessage = "Frame width does not match dataset metadata.";
            return false;
        }

        if (m_metadata.cameraHeight != 0 && frame.image.rows != m_metadata.cameraHeight)
        {
            errorMessage = "Frame height does not match dataset metadata.";
            return false;
        }

        const auto imagePath = m_directory / "frames" / frameFilename(frame.sequence);

        try
        {
            if (!cv::imwrite(imagePath.string(), frame.image))
            {
                errorMessage = "Could not write frame: " + imagePath.string();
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
    }

    bool DatasetWriter::writeEvent( const ScanEvent& event, std::string& errorMessage)
    {
        if (!m_isOpen)
        {
            errorMessage = "Dataset writer is not open.";
            return false;
        }

        if (event.sequence == 0 || event.sequence <= m_lastEventSequence)
        {
            errorMessage = "Event sequence numbers must be positive and increasing.";
            return false;
        }

        if (!isValidEventType(event.type))
        {
            errorMessage = "Event type must not be empty or contain commas/newlines.";
            return false;
        }

        m_eventFile << event.sequence << ',' << event.deviceTimestampUs << ','
            << event.hostReceiptTimestampNs << ',' << event.type << ','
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

        m_eventFile.close();

        if (m_eventFile.fail())
        {
            errorMessage = "Failed to close event file.";
            m_isOpen = false;
            return false;
        }

        const bool metadataWritten = writeMetadata(errorMessage);

        m_isOpen = false;
        return metadataWritten;
    }

    bool DatasetWriter::writeMetadata(std::string& errorMessage)
    {
        try
        {
            const auto metadataPath = m_directory / "metadata.yaml";

            cv::FileStorage storage( metadataPath.string(), cv::FileStorage::WRITE);

            if (!storage.isOpened())
            {
                errorMessage = "Could not open metadata file: " + metadataPath.string();
                return false;
            }

            storage << "format_version" << m_metadata.formatVersion;
            storage << "camera_width" << m_metadata.cameraWidth;
            storage << "camera_height" << m_metadata.cameraHeight;
            storage << "camera_fps" << m_metadata.cameraFps;
            storage << "calibration_file" << m_metadata.calibrationFile;
            storage << "frame_count"  << static_cast<double>(m_metadata.frameCount);
            storage << "event_count" << static_cast<double>(m_metadata.eventCount);

            storage.release();
            return true;
        }
        catch (const cv::Exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
    }

    bool DatasetReader::open(const std::filesystem::path& directory, std::string& errorMessage)
    {
        const auto metadataPath = directory / "metadata.yaml";

        cv::FileStorage storage( metadataPath.string(), cv::FileStorage::READ);

        if (!storage.isOpened())
        {
            errorMessage = "Could not open dataset metadata: " + metadataPath.string();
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

        m_metadata.frameCount = static_cast<std::uint64_t>(frameCount);
        m_metadata.eventCount = static_cast<std::uint64_t>(eventCount);

        storage.release();

        if (m_metadata.formatVersion != 1)
        {
            errorMessage = "Unsupported dataset format version.";
            return false;
        }

        m_directory = directory;
        m_isOpen = true;

        return true;
    }

    const DatasetMetadata& DatasetReader::metadata() const
    {
        return m_metadata;
    }

    bool DatasetReader::readFrame( std::uint64_t sequence, FrameRecord& frame, std::string& errorMessage) const
    {
        if (!m_isOpen)
        {
            errorMessage = "Dataset reader is not open.";
            return false;
        }

        const auto imagePath = m_directory / "frames" / frameFilename(sequence);

        frame.image = cv::imread( imagePath.string(), cv::IMREAD_COLOR);

        if (frame.image.empty())
        {
            errorMessage = "Could not read frame: " + imagePath.string();
            return false;
        }

        frame.sequence = sequence;
        frame.timestampNs = 0;

        return true;
    }

    bool DatasetReader::readEvents( std::vector<ScanEvent>& events, std::string& errorMessage) const
    {
        if (!m_isOpen)
        {
            errorMessage = "Dataset reader is not open.";
            return false;
        }

        const auto eventPath = m_directory / "events" / "events.csv";
        std::ifstream file(eventPath);

        if (!file.is_open())
        {
            errorMessage = "Could not open event file: " + eventPath.string();
            return false;
        }

        std::string line;

        if (!std::getline(file, line) || line != "sequence,device_timestamp_us," "host_receipt_timestamp_ns,type,value")
        {
            errorMessage = "Invalid event CSV header.";
            return false;
        }

        events.clear();

        while (std::getline(file, line))
        {
            std::istringstream stream(line);
            std::string field;
            ScanEvent event;

            try
            {
                if (!std::getline(stream, field, ','))
                {
                    throw std::runtime_error("Missing sequence");
                }
                event.sequence = std::stoull(field);

                if (!std::getline(stream, field, ',')){
                    throw std::runtime_error("Missing device timestamp");
                }
                event.deviceTimestampUs = std::stoull(field);

                if (!std::getline(stream, field, ',')){
                    throw std::runtime_error("Missing host timestamp");
                }
                event.hostReceiptTimestampNs = std::stoll(field);

                if (!std::getline(stream, event.type, ',')){
                    throw std::runtime_error("Missing event type");
                }
                if (!std::getline(stream, field, ',')){
                    throw std::runtime_error("Missing event value");
                }
                event.value = std::stoll(field);
            }
            catch (const std::exception& exception)
            {
                errorMessage = "Invalid event CSV row: " + std::string(exception.what());
                return false;
            }

            events.push_back(std::move(event));
        }

        return true;
    }

}   // namespace rs::io