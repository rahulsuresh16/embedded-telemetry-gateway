#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <chrono>
#include <iomanip>

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "packet.h"
#include "ring_buffer.h"

constexpr int PORT = 8080;
constexpr int MAX_CONNECTIONS = 10;
constexpr std::size_t BUFFER_SIZE = 20;

// ==================================================
// Shared ring buffer
// ==================================================

RingBuffer<TelemetryPacket, BUFFER_SIZE> telemetryBuffer;

// ==================================================
// Synchronization
// ==================================================

std::mutex consoleMutex;

// ==================================================
// Statistics
// ==================================================

std::atomic<uint64_t> packetsReceived{0};
std::atomic<uint64_t> validPackets{0};
std::atomic<uint64_t> invalidPackets{0};
std::atomic<uint64_t> packetsProcessed{0};

std::atomic<uint64_t> totalProcessingTimeUs{0};

std::atomic<std::size_t> maximumBufferUsage{0};

std::atomic<int> connectedDevices{0};

// ==================================================
// Update maximum buffer usage
// ==================================================

void updateMaximumBufferUsage()
{
    std::size_t current =
        telemetryBuffer.size();

    std::size_t previous =
        maximumBufferUsage.load();

    while (
        current > previous &&
        !maximumBufferUsage.compare_exchange_weak(
            previous,
            current
        )
    )
    {
        // previous is updated automatically
    }
}

// ==================================================
// Processing thread
// ==================================================

void processingThread()
{
    while (true)
    {
        // Wait for packet
        TelemetryPacket packet =
            telemetryBuffer.pop();

        auto start =
            std::chrono::steady_clock::now();

        // Simulate application processing
        std::this_thread::sleep_for(
            std::chrono::milliseconds(10)
        );

        packetsProcessed++;

        auto end =
            std::chrono::steady_clock::now();

        uint64_t processingTime =
            std::chrono::duration_cast<
                std::chrono::microseconds
            >(end - start)
                .count();

        totalProcessingTimeUs +=
            processingTime;

        {
            std::lock_guard<std::mutex> lock(
                consoleMutex
            );

            std::cout
                << "\n================================"
                << std::endl;

            std::cout
                << "[PROCESSING THREAD]"
                << std::endl;

            std::cout
                << "Device ID   : "
                << static_cast<int>(
                    packet.deviceId
                )
                << std::endl;

            std::cout
                << "Temperature : "
                << packet.data.temperature
                << " C"
                << std::endl;

            std::cout
                << "Humidity    : "
                << packet.data.humidity
                << " %"
                << std::endl;

            std::cout
                << "Battery     : "
                << packet.data.battery
                << " %"
                << std::endl;

            std::cout
                << "Processing  : "
                << processingTime
                << " us"
                << std::endl;

            std::cout
                << "Buffer Size : "
                << telemetryBuffer.size()
                << std::endl;

            std::cout
                << "================================"
                << std::endl;
        }
    }
}

// ==================================================
// Device network thread
// ==================================================

void handleDevice(
    int clientSocket,
    int deviceNumber
)
{
    connectedDevices++;

    {
        std::lock_guard<std::mutex> lock(
            consoleMutex
        );

        std::cout
            << "\n[NETWORK THREAD "
            << std::this_thread::get_id()
            << "] Device "
            << deviceNumber
            << " connected."
            << std::endl;

        std::cout
            << "Connected devices: "
            << connectedDevices.load()
            << std::endl;
    }

    const std::size_t PACKET_SIZE =
        4 + sizeof(SensorData) + 1;

    while (true)
    {
        std::vector<uint8_t> buffer(
            PACKET_SIZE
        );

        ssize_t received =
            recv(
                clientSocket,
                buffer.data(),
                PACKET_SIZE,
                MSG_WAITALL
            );

        if (received == 0)
        {
            break;
        }

        if (received < 0)
        {
            std::lock_guard<std::mutex> lock(
                consoleMutex
            );

            std::cerr
                << "[NETWORK THREAD "
                << std::this_thread::get_id()
                << "] Receive error."
                << std::endl;

            break;
        }

        if (received !=
            static_cast<ssize_t>(PACKET_SIZE))
        {
            std::lock_guard<std::mutex> lock(
                consoleMutex
            );

            std::cerr
                << "[NETWORK THREAD "
                << std::this_thread::get_id()
                << "] Incomplete packet."
                << std::endl;

            break;
        }

        packetsReceived++;

        // ------------------------------------------
        // Deserialize and validate CRC
        // ------------------------------------------

        TelemetryPacket packet{};

        bool valid =
            deserializePacket(
                buffer,
                packet
            );

        if (!valid)
        {
            invalidPackets++;

            std::lock_guard<std::mutex> lock(
                consoleMutex
            );

            std::cout
                << "[NETWORK THREAD "
                << std::this_thread::get_id()
                << "] INVALID packet from Device "
                << deviceNumber
                << std::endl;

            continue;
        }

        validPackets++;

        // ------------------------------------------
        // Push into ring buffer
        // ------------------------------------------

        telemetryBuffer.push(packet);

        updateMaximumBufferUsage();

        {
            std::lock_guard<std::mutex> lock(
                consoleMutex
            );

            std::cout
                << "[NETWORK THREAD "
                << std::this_thread::get_id()
                << "] Device "
                << deviceNumber
                << " -> packet received"
                << std::endl;
        }
    }

    close(clientSocket);

    connectedDevices--;

    {
        std::lock_guard<std::mutex> lock(
            consoleMutex
        );

        std::cout
            << "[NETWORK THREAD "
            << std::this_thread::get_id()
            << "] Device "
            << deviceNumber
            << " disconnected."
            << std::endl;
    }
}

// ==================================================
// Statistics display
// ==================================================

void printStatistics()
{
    uint64_t received =
        packetsReceived.load();

    uint64_t valid =
        validPackets.load();

    uint64_t invalid =
        invalidPackets.load();

    uint64_t processed =
        packetsProcessed.load();

    uint64_t totalTime =
        totalProcessingTimeUs.load();

    double averageProcessingTime = 0.0;

    if (processed > 0)
    {
        averageProcessingTime =
            static_cast<double>(totalTime) /
            processed;
    }

    std::cout
        << "\n\n=========================================="
        << std::endl;

    std::cout
        << "        TELEMETRY GATEWAY STATS"
        << std::endl;

    std::cout
        << "=========================================="
        << std::endl;

    std::cout
        << "Packets Received       : "
        << received
        << std::endl;

    std::cout
        << "Valid Packets          : "
        << valid
        << std::endl;

    std::cout
        << "Invalid Packets        : "
        << invalid
        << std::endl;

    std::cout
        << "Packets Processed      : "
        << processed
        << std::endl;

    std::cout
        << "Connected Devices      : "
        << connectedDevices.load()
        << std::endl;

    std::cout
        << "Maximum Buffer Usage   : "
        << maximumBufferUsage.load()
        << " / "
        << BUFFER_SIZE
        << std::endl;

    std::cout
        << std::fixed
        << std::setprecision(2);

    std::cout
        << "Average Processing     : "
        << averageProcessingTime
        << " us"
        << std::endl;

    std::cout
        << "=========================================="
        << std::endl;
}

// ==================================================
// Main
// ==================================================

int main()
{
    std::cout
        << "=========================================="
        << std::endl;

    std::cout
        << "     EMBEDDED TELEMETRY GATEWAY"
        << std::endl;

    std::cout
        << " TCP + THREADS + CRC + RING BUFFER"
        << std::endl;

    std::cout
        << "=========================================="
        << std::endl;

    // ----------------------------------------------
    // Create socket
    // ----------------------------------------------

    int serverSocket =
        socket(
            AF_INET,
            SOCK_STREAM,
            0
        );

    if (serverSocket < 0)
    {
        std::cerr
            << "Socket creation failed!"
            << std::endl;

        return 1;
    }

    int option = 1;

    setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        &option,
        sizeof(option)
    );

    sockaddr_in serverAddress{};

    serverAddress.sin_family =
        AF_INET;

    serverAddress.sin_addr.s_addr =
        INADDR_ANY;

    serverAddress.sin_port =
        htons(PORT);

    // ----------------------------------------------
    // Bind
    // ----------------------------------------------

    if (bind(
            serverSocket,
            (sockaddr*)&serverAddress,
            sizeof(serverAddress)
        ) < 0)
    {
        std::cerr
            << "Bind failed!"
            << std::endl;

        close(serverSocket);

        return 1;
    }

    // ----------------------------------------------
    // Listen
    // ----------------------------------------------

    if (listen(
            serverSocket,
            MAX_CONNECTIONS
        ) < 0)
    {
        std::cerr
            << "Listen failed!"
            << std::endl;

        close(serverSocket);

        return 1;
    }

    std::cout
        << "Gateway listening on TCP port "
        << PORT
        << std::endl;

    std::cout
        << "Ring buffer capacity: "
        << BUFFER_SIZE
        << std::endl;

    // ----------------------------------------------
    // Start processing thread
    // ----------------------------------------------

    std::thread processor(
        processingThread
    );

    processor.detach();

    // ----------------------------------------------
    // Statistics thread
    // ----------------------------------------------

    std::thread statisticsThread(
        []()
        {
            while (true)
            {
                std::this_thread::sleep_for(
                    std::chrono::seconds(5)
                );

                printStatistics();
            }
        }
    );

    statisticsThread.detach();

    // ----------------------------------------------
    // Accept devices
    // ----------------------------------------------

    int deviceNumber = 0;

    while (true)
    {
        sockaddr_in clientAddress{};

        socklen_t clientLength =
            sizeof(clientAddress);

        int clientSocket =
            accept(
                serverSocket,
                (sockaddr*)&clientAddress,
                &clientLength
            );

        if (clientSocket < 0)
        {
            std::cerr
                << "Accept failed!"
                << std::endl;

            continue;
        }

        deviceNumber++;

        std::thread deviceThread(
            handleDevice,
            clientSocket,
            deviceNumber
        );

        deviceThread.detach();
    }

    close(serverSocket);

    return 0;
}