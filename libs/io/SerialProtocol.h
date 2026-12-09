#ifndef RS_SERIAL_PROTOCOL_H
#define RS_SERIAL_PROTOCOL_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Protocols to convert incoming messages into validated Roomscan events

namespace rs::io
{
    enum class ProtocolMessageType
    {
        DeviceInfo,
        Event
    };

    struct ProtocolMessage
    {
        ProtocolMessageType type = ProtocolMessageType::Event;

        // Device information (eg: from esp)
        int protocolVersion = 0;
        std::string deviceType;
        std::string firmwareVersion;

        // Event information
        std::uint64_t sequence = 0;
        std::uint64_t deviceTimestampUs = 0;
        std::string eventType;
        std::int32_t value = 0;

        // True if one or more sequence numbers were skipped.
        bool sequenceGap = false;
    };

    struct ProtocolStatistics
    {
        std::uint64_t validMessages = 0;
        std::uint64_t invalidMessages = 0;
        std::uint64_t sequenceGaps = 0;
    };

    class SerialProtocolParser
    {
    public:
        static constexpr std::size_t maxLineLength = 256;

        // Feed any available serial bytes.
        // A read may contain a partial line or several complete lines.
        std::vector<ProtocolMessage> feed(std::string_view bytes);

        const ProtocolStatistics& statistics() const noexcept;

        void reset() noexcept;

    private:
        bool parseLine(std::string_view line, ProtocolMessage& message);

        std::string m_buffer;
        bool m_discardUntilNewline = false;

        bool m_hasLastSequence = false;
        std::uint64_t m_lastSequence = 0;

        ProtocolStatistics m_statistics;
    };
}


#endif