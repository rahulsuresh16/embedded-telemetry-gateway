#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <cstdlib>

#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include "packet.h"

constexpr int PORT = 8080;

int main(int argc, char* argv[])
{
    // --------------------------------------------------
    // Device ID
    // --------------------------------------------------

    int deviceId = 1;

    if (argc > 1)
    {
        deviceId = std::atoi(argv[1]);
    }

    std::cout
        << "================================"
        << std::endl;

    std::cout
        << " EMBEDDED DEVICE SIMULATOR"
        << std::endl;

    std::cout
        << " Device ID: "
        << deviceId
        << std::endl;

    std::cout
        << "================================"
        << std::endl;

    // --------------------------------------------------
    // Create TCP socket
    // --------------------------------------------------

    int deviceSocket =
        socket(
            AF_INET,
            SOCK_STREAM,
            0
        );

    if (deviceSocket < 0)
    {
        std::cerr
            << "Socket creation failed!"
            << std::endl;

        return 1;
    }

    // --------------------------------------------------
    // Gateway address
    // --------------------------------------------------

    sockaddr_in gatewayAddress{};

    gatewayAddress.sin_family =
        AF_INET;

    gatewayAddress.sin_port =
        htons(PORT);

    if (inet_pton(
            AF_INET,
            "127.0.0.1",
            &gatewayAddress.sin_addr
        ) <= 0)
    {
        std::cerr
            << "Invalid gateway address!"
            << std::endl;

        close(deviceSocket);

        return 1;
    }

    // --------------------------------------------------
    // Connect
    // --------------------------------------------------

    if (connect(
            deviceSocket,
            (sockaddr*)&gatewayAddress,
            sizeof(gatewayAddress)
        ) < 0)
    {
        std::cerr
            << "Connection to gateway failed!"
            << std::endl;

        close(deviceSocket);

        return 1;
    }

    std::cout
        << "Connected to gateway."
        << std::endl;

    // --------------------------------------------------
    // Send 10 telemetry packets
    // --------------------------------------------------

    for (int i = 0; i < 10; i++)
    {
        float temperature =
            24.0f +
            deviceId +
            (i * 0.5f);

        float humidity =
            55.0f +
            deviceId +
            i;

        float battery =
            100.0f -
            (i * 2.0f);

        // Create valid packet
        TelemetryPacket packet =
            createPacket(
                static_cast<uint8_t>(deviceId),
                temperature,
                humidity,
                battery
            );

        // Convert packet to bytes
        std::vector<uint8_t> bytes =
            serializePacket(packet);

        // --------------------------------------------------
        // CRC FAULT INJECTION
        // --------------------------------------------------

        bool corruptPacket =
            (deviceId == 3 && i == 4);

        if (corruptPacket)
        {
            std::cout
                << "\n*** FAULT INJECTION ***"
                << std::endl;

            std::cout
                << "Corrupting packet #"
                << i + 1
                << std::endl;

            // Change one byte in sensor data.
            // We intentionally DO NOT recalculate CRC.
            bytes[5] ^= 0xFF;

            std::cout
                << "CRC should fail at gateway."
                << std::endl;
        }

        // --------------------------------------------------
        // Send complete packet
        // --------------------------------------------------

        size_t totalSent = 0;

        while (totalSent < bytes.size())
        {
            ssize_t sent =
                send(
                    deviceSocket,
                    bytes.data() + totalSent,
                    bytes.size() - totalSent,
                    0
                );

            if (sent <= 0)
            {
                std::cerr
                    << "Send failed!"
                    << std::endl;

                close(deviceSocket);

                return 1;
            }

            totalSent += sent;
        }

        std::cout
            << "\nTelemetry sent:"
            << std::endl;

        std::cout
            << "Temperature: "
            << temperature
            << " C"
            << std::endl;

        std::cout
            << "Humidity   : "
            << humidity
            << " %"
            << std::endl;

        std::cout
            << "Battery    : "
            << battery
            << " %"
            << std::endl;

        // Wait before next packet
        std::this_thread::sleep_for(
            std::chrono::milliseconds(500)
        );
    }

    std::cout
        << "\nDevice "
        << deviceId
        << " finished sending data."
        << std::endl;

    close(deviceSocket);

    return 0;
}