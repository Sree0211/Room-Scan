#include "SerialProtocol.h"

#include <charconv>
#include <utility>

namespace rs::io
{
    namespace
    {
        std::vector<std::string_view> splitFields(
            std::string_view line)
        {
            std::vector<std::string_view> fields;

            std::size_t start = 0;

            while (true)
            {
                const std::size_t separator = line.find(',', start);

                if (separator == std::string_view::npos)
                {
                    fields.push_back(line.substr(start));
                    break;
                }

                fields.push_back(line.substr(start, separator - start));

                start = separator + 1;
            }

            return fields;
        }

        template<typename T>
        bool parseInteger(
            std::string_view text,
            T& value)
        {
            if (text.empty())
            {
                return false;
            }

            const char* begin = text.data();
            const char* end = begin + text.size();

            const auto result = std::from_chars(begin, end, value);

            return result.ec == std::errc{} &&
                   result.ptr == end;
        }

        bool isValidEventName(std::string_view name)
        {
            if (name.empty())
            {
                return false;
            }

            for (const char character : name)
            {
                const bool valid = (character >= 'A' && character <= 'Z') ||
                    (character >= '0' && character <= '9') || character == '_';

                if (!valid)
                {
                    return false;
                }
            }

            return true;
        }
    }

    std::vector<ProtocolMessage> SerialProtocolParser::feed(std::string_view bytes)
    {
        std::vector<ProtocolMessage> messages;

        for (const char character : bytes)
        {
            if (m_discardUntilNewline)
            {
                if (character == '\n')
                {
                    m_discardUntilNewline = false;
                    ++m_statistics.invalidMessages;
                }

                continue;
            }

            if (character == '\n')
            {
                if (!m_buffer.empty() &&
                    m_buffer.back() == '\r')
                {
                    m_buffer.pop_back();
                }

                if (!m_buffer.empty())
                {
                    ProtocolMessage message;

                    if (parseLine(m_buffer, message))
                    {
                        messages.push_back(std::move(message));
                        ++m_statistics.validMessages;
                    }
                    else
                    {
                        ++m_statistics.invalidMessages;
                    }
                }

                m_buffer.clear();
                continue;
            }

            if (m_buffer.size() >= maxLineLength)
            {
                m_buffer.clear();
                m_discardUntilNewline = true;
                continue;
            }

            m_buffer.push_back(character);
        }

        return messages;
    }

    bool SerialProtocolParser::parseLine(std::string_view line, ProtocolMessage& message)
    {
        const auto fields = splitFields(line);

        // Device identification:
        // ROOMSCAN,1,ESP32_S3,0.1.0
        if (fields.size() == 4 && fields[0] == "ROOMSCAN")
        {
            int version = 0;

            if (!parseInteger(fields[1], version) || version != 1 ||
                fields[2].empty() || fields[3].empty())
            {
                return false;
            }

            message.type = ProtocolMessageType::DeviceInfo;
            message.protocolVersion = version;
            message.deviceType = fields[2];
            message.firmwareVersion = fields[3];

            // A new device identification starts a new event session.
            m_hasLastSequence = false;
            m_lastSequence = 0;

            return true;
        }

        // Event:
        // V1,sequence,timestamp_us,event_type,value
        if (fields.size() != 5 || fields[0] != "V1")
        {
            return false;
        }

        std::uint64_t sequence = 0;
        std::uint64_t timestampUs = 0;
        std::int32_t value = 0;

        if (!parseInteger(fields[1], sequence) || !parseInteger(fields[2], timestampUs) ||
            !parseInteger(fields[4], value) || sequence == 0 || !isValidEventName(fields[3]))
        {
            return false;
        }

        if (m_hasLastSequence &&
            sequence <= m_lastSequence)
        {
            return false;
        }

        message.type = ProtocolMessageType::Event;
        message.sequence = sequence;
        message.deviceTimestampUs = timestampUs;
        message.eventType = fields[3];
        message.value = value;

        if (m_hasLastSequence &&
            sequence - m_lastSequence > 1)
        {
            message.sequenceGap = true;
            m_statistics.sequenceGaps += sequence - m_lastSequence - 1;
        }

        m_lastSequence = sequence;
        m_hasLastSequence = true;

        return true;
    }

    const ProtocolStatistics& SerialProtocolParser::statistics() const noexcept
    {
        return m_statistics;
    }

    void SerialProtocolParser::reset() noexcept
    {
        m_buffer.clear();
        m_discardUntilNewline = false;

        m_hasLastSequence = false;
        m_lastSequence = 0;

        m_statistics = {};
    }
}