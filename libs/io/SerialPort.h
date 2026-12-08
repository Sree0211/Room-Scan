
#ifndef RS_SERIAL_PORT_H
#define RS_SERIAL_PORT_H

#include <cstddef>
#include <string>

namespace rs::io
{
    class SerialPort
    {
    public:
        SerialPort() = default;
        ~SerialPort();

        SerialPort(const SerialPort&) = delete;
        SerialPort& operator=(const SerialPort&) = delete;

        bool open(const std::string& device, std::string& errorMessage);
        int readBuffer(char* buffer, std::size_t size, std::string& errorMessage);
        void close() noexcept;

    private:
        int m_fileDescriptor = -1;
    };
}

#endif
