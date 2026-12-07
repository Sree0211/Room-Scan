
#include "DatasetV1.h"
#include "SerialPort.h"
#include "SerialProtocol.h"

#include <opencv2/videoio.hpp>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <iostream>
#include <limits>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace
{
    volatile std::sig_atomic_t g_running = 1;

    void handleSignal(int)
    {
        g_running = 0;
    }

    rs::TimestampNS currentTimestampNs()
    {
        const auto now = std::chrono::steady_clock::now();
        const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                now.time_since_epoch());

        return elapsed.count();
    }

    void serialWorker(
        rs::io::SerialPort& serialPort,
        std::atomic<bool>& serialRunning,
        std::atomic<bool>& serialFailed,
        std::queue<rs::ScanEvent>& eventQueue,
        std::mutex& eventMutex,
        std::string& serialError,
        std::mutex& errorMutex)
    {
        rs::io::SerialProtocolParser parser;
        char buffer[128];

        while (serialRunning && g_running)
        {
            std::string errorMessage;

            const int count = serialPort.readSome(buffer, sizeof(buffer), errorMessage);

            if (count < 0)
            {
                {
                    std::lock_guard<std::mutex> lock(errorMutex);
                    serialError = errorMessage;
                }

                serialFailed = true;
                break;
            }

            if (count == 0)
            {
                continue;
            }

            const auto messages = parser.feed(std::string_view(buffer, static_cast<std::size_t>(count)));

            for (const auto& message : messages)
            {
                if (message.type == rs::io::ProtocolMessageType::DeviceInfo)
                {
                    std::cout << "ESP32: " << message.deviceType << ", firmware " 
                        << message.firmwareVersion << '\n';
                    continue;
                }

                if (message.deviceTimestampUs > static_cast<std::uint64_t>(
                        std::numeric_limits<std::int64_t>::max()))
                {
                    continue;
                }

                rs::ScanEvent event;
                event.sequence = message.sequence;
                event.deviceTimestampUs = static_cast<std::int64_t>(message.deviceTimestampUs);
                event.hostReceiptTimestampNs = currentTimestampNs();
                event.type = message.eventType;
                event.value = message.value;

                if (message.sequenceGap)
                {
                    std::cerr << "Warning: ESP32 event sequence gap detected." << '\n';
                }

                std::lock_guard<std::mutex> lock(eventMutex);
                eventQueue.push(std::move(event));
            }
        }
    }
}

int main(int argc, char* argv[])
{
    if (argc < 3 || argc > 4)
    {
        std::cerr << "Usage: rs_record <dataset_dir> <serial_port> [camera_index]\n";
        return 1;
    }

    int cameraIndex = 0;

    if (argc == 4)
    {
        try
        {
            cameraIndex = std::stoi(argv[3]);
        }
        catch (const std::exception&)
        {
            std::cerr << "Invalid camera index.\n";
            return 1;
        }
    }

    std::signal(SIGINT, handleSignal);

    const std::string datasetDirectory = argv[1];
    const std::string serialDevice = argv[2];

    cv::VideoCapture camera(cameraIndex, cv::CAP_ANY);

    if (!camera.isOpened())
    {
        std::cerr << "Could not open camera " << cameraIndex << '\n';
        return 1;
    }

    rs::io::SerialPort serialPort;
    std::string errorMessage;

    if (!serialPort.open(serialDevice, errorMessage))
    {
        std::cerr << errorMessage << '\n';
        return 1;
    }

    rs::DatasetMetadata metadata;

    const double cameraFps = camera.get(cv::CAP_PROP_FPS);

    if (cameraFps > 0.0 && cameraFps < 1000.0)
    {
        metadata.cameraFps = static_cast<float>(cameraFps);
    }

    rs::io::DatasetWriter writer;

    if (!writer.open(datasetDirectory, metadata, errorMessage))
    {
        std::cerr << "Could not create dataset: " << errorMessage << '\n';
        return 1;
    }

    std::queue<rs::ScanEvent> eventQueue;
    std::mutex eventMutex;

    std::string serialError;
    std::mutex errorMutex;

    std::atomic<bool> serialRunning{true};
    std::atomic<bool> serialFailed{false};

    std::thread serialThread(
        serialWorker,
        std::ref(serialPort),
        std::ref(serialRunning),
        std::ref(serialFailed),
        std::ref(eventQueue),
        std::ref(eventMutex),
        std::ref(serialError),
        std::ref(errorMutex));

    std::cout << "Recording started.\n";
    std::cout << "Press Ctrl+C to stop.\n";

    std::uint64_t frameSequence = 0;
    bool recordingSucceeded = true;

    while (g_running && !serialFailed)
    {
        cv::Mat image;

        if (!camera.read(image) || image.empty())
        {
            errorMessage = "Camera frame capture failed.";
            recordingSucceeded = false;
            break;
        }

        rs::FrameRecord frame;
        frame.sequence = ++frameSequence;
        frame.timestampNs = currentTimestampNs();
        frame.image = std::move(image);

        if (!writer.writeFrame(frame, errorMessage))
        {
            recordingSucceeded = false;
            break;
        }

        std::queue<rs::ScanEvent> pendingEvents;
        {
            std::lock_guard<std::mutex> lock(eventMutex);
            std::swap(pendingEvents, eventQueue);
        }

        while (!pendingEvents.empty())
        {
            if (!writer.writeEvent(pendingEvents.front(), errorMessage))
            {
                recordingSucceeded = false;
                break;
            }

            pendingEvents.pop();
        }

        if (!recordingSucceeded)
        {
            break;
        }
    }

    serialRunning = false;
    serialThread.join();

    std::queue<rs::ScanEvent> pendingEvents;
    {
        std::lock_guard<std::mutex> lock(eventMutex);
        std::swap(pendingEvents, eventQueue);
    }

    while (!pendingEvents.empty() && recordingSucceeded)
    {
        if (!writer.writeEvent(pendingEvents.front(), errorMessage))
        {
            recordingSucceeded = false;
            break;
        }

        pendingEvents.pop();
    }

    camera.release();

    if (!writer.close(errorMessage))
    {
        recordingSucceeded = false;
    }

    if (serialFailed)
    {
        std::lock_guard<std::mutex> lock(errorMutex);
        std::cerr << serialError << '\n';
        recordingSucceeded = false;
    }

    if (!recordingSucceeded)
    {
        std::cerr << "Recording failed: " << errorMessage << '\n';
        return 1;
    }

    std::cout << "Recording stopped.\n";
    std::cout << "Frames saved: " << frameSequence << '\n';

    return 0;
}
