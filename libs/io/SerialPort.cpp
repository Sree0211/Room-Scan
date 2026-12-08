
#include "SerialPort.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

namespace rs::io
{
    SerialPort::~SerialPort()
    {
        close();
    }

    bool SerialPort::open(const std::string& device, std::string& errorMessage)
    {
        close();

        m_fileDescriptor = ::open(device.c_str(), O_RDWR | O_NOCTTY);

        if (m_fileDescriptor < 0)
        {
            errorMessage = "Could not open serial port: ";
            errorMessage += std::strerror(errno);
            return false;
        }

        termios options{};

        if (tcgetattr(m_fileDescriptor, &options) != 0)
        {
            errorMessage = "Could not read serial settings: ";
            errorMessage += std::strerror(errno);
            close();
            return false;
        }

        if (cfsetispeed(&options, B115200) != 0 || cfsetospeed(&options, B115200) != 0)
        {
            errorMessage = "Could not set baud rate: ";
            errorMessage += std::strerror(errno);
            close();
            return false;
        }

        options.c_cflag &= ~PARENB;
        options.c_cflag &= ~CSTOPB;
        options.c_cflag &= ~CSIZE;
        options.c_cflag |= CS8;
        options.c_cflag |= CLOCAL | CREAD;

        options.c_lflag &= ~ICANON;
        options.c_lflag &= ~ECHO;
        options.c_lflag &= ~ECHOE;
        options.c_lflag &= ~ISIG;

        options.c_iflag &= ~(IXON | IXOFF | IXANY);
        options.c_oflag &= ~OPOST;

        options.c_cc[VMIN] = 0;     // No minimum number of bytes req.
        options.c_cc[VTIME] = 1;    // wait upto 0.1 secs for input

        if (tcsetattr(m_fileDescriptor, TCSANOW, &options) != 0)
        {
            errorMessage = "Could not set serial settings: ";
            errorMessage += std::strerror(errno);
            close();
            return false;
        }

        tcflush(m_fileDescriptor, TCIFLUSH);

        errorMessage.clear();
        return true;
    }

    int SerialPort::readBuffer(char* buffer, std::size_t size, std::string& errorMessage)
    {
        if (m_fileDescriptor < 0)
        {
            errorMessage = "Serial port is not open.";
            return -1;
        }

        const ssize_t count = ::read(m_fileDescriptor, buffer, size);

        if (count < 0)
        {
            if (errno == EINTR) // If operation was interrupted by a signal
            {
                return 0;
            }

            errorMessage = "Serial read failed: ";
            errorMessage += std::strerror(errno);
            return -1;
        }

        return static_cast<int>(count);
    }

    void SerialPort::close() noexcept
    {
        if (m_fileDescriptor >= 0)
        {
            ::close(m_fileDescriptor);
            m_fileDescriptor = -1;
        }
    }
}
