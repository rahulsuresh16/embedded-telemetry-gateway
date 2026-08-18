#include "packet.h"

#include <iostream>
#include <cstring>

// ==================================================
// CRC CALCULATION
// ==================================================

uint8_t calculateCRC(
    const std::vector<uint8_t>& data
)
{
    uint8_t crc = 0x00;

    for (uint8_t byte : data)
    {
        crc ^= byte;

        for (int i = 0; i < 8; i++)
        {
            if (crc & 0x80)
            {
                crc = (crc << 1) ^ 0x07;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    return crc;
}

// ==================================================
// CREATE PACKET
// ==================================================

TelemetryPacket createPacket(
    uint8_t deviceId,
    float temperature,
    float humidity,
    float battery
)
{
    TelemetryPacket packet{};

    packet.startByte = PACKET_START;

    packet.deviceId = deviceId;

    packet.packetType = SENSOR_DATA;

    packet.payloadLength =
        sizeof(SensorData);

    packet.data.temperature =
        temperature;

    packet.data.humidity =
        humidity;

    packet.data.battery =
        battery;

    // ----------------------------------------------
    // Prepare bytes for CRC
    // ----------------------------------------------

    std::vector<uint8_t> crcData;

    crcData.push_back(packet.startByte);
    crcData.push_back(packet.deviceId);
    crcData.push_back(packet.packetType);
    crcData.push_back(packet.payloadLength);

    const uint8_t* dataBytes =
        reinterpret_cast<const uint8_t*>(
            &packet.data
        );

    for (size_t i = 0;
         i < sizeof(SensorData);
         i++)
    {
        crcData.push_back(dataBytes[i]);
    }

    // Calculate CRC
    packet.crc =
        calculateCRC(crcData);

    return packet;
}

// ==================================================
// SERIALIZE PACKET
// ==================================================

std::vector<uint8_t> serializePacket(
    const TelemetryPacket& packet
)
{
    std::vector<uint8_t> bytes;

    // Header
    bytes.push_back(packet.startByte);
    bytes.push_back(packet.deviceId);
    bytes.push_back(packet.packetType);
    bytes.push_back(packet.payloadLength);

    // Sensor data
    const uint8_t* dataBytes =
        reinterpret_cast<const uint8_t*>(
            &packet.data
        );

    for (size_t i = 0;
         i < sizeof(SensorData);
         i++)
    {
        bytes.push_back(dataBytes[i]);
    }

    // CRC
    bytes.push_back(packet.crc);

    return bytes;
}

// ==================================================
// DESERIALIZE PACKET
// ==================================================

bool deserializePacket(
    const std::vector<uint8_t>& bytes,
    TelemetryPacket& packet
)
{
    const size_t expectedSize =
        4 +
        sizeof(SensorData) +
        1;

    // ----------------------------------------------
    // Check packet size
    // ----------------------------------------------

    if (bytes.size() != expectedSize)
    {
        std::cout
            << "Invalid packet size!"
            << std::endl;

        return false;
    }

    // ----------------------------------------------
    // Read header
    // ----------------------------------------------

    packet.startByte = bytes[0];

    packet.deviceId = bytes[1];

    packet.packetType = bytes[2];

    packet.payloadLength = bytes[3];

    // ----------------------------------------------
    // Check start byte
    // ----------------------------------------------

    if (packet.startByte != PACKET_START)
    {
        std::cout
            << "Invalid start byte!"
            << std::endl;

        return false;
    }

    // ----------------------------------------------
    // Copy sensor data
    // ----------------------------------------------

    std::memcpy(
        &packet.data,
        &bytes[4],
        sizeof(SensorData)
    );

    // ----------------------------------------------
    // Get received CRC
    // ----------------------------------------------

    packet.crc =
        bytes[4 + sizeof(SensorData)];

    // ----------------------------------------------
    // Recalculate CRC
    // ----------------------------------------------

    std::vector<uint8_t> crcData;

    for (size_t i = 0;
         i < bytes.size() - 1;
         i++)
    {
        crcData.push_back(bytes[i]);
    }

    uint8_t calculatedCRC =
        calculateCRC(crcData);

    // ----------------------------------------------
    // Compare CRC
    // ----------------------------------------------

    if (calculatedCRC != packet.crc)
    {
        std::cout
            << "CRC ERROR!"
            << std::endl;

        std::cout
            << "Received CRC  : "
            << static_cast<int>(packet.crc)
            << std::endl;

        std::cout
            << "Calculated CRC: "
            << static_cast<int>(calculatedCRC)
            << std::endl;

        return false;
    }

    return true;
}

// ==================================================
// PRINT PACKET
// ==================================================

void printPacket(
    const TelemetryPacket& packet
)
{
    std::cout
        << "\n-----------------------------"
        << std::endl;

    std::cout
        << "Telemetry Packet"
        << std::endl;

    std::cout
        << "-----------------------------"
        << std::endl;

    std::cout
        << "Device ID    : "
        << static_cast<int>(packet.deviceId)
        << std::endl;

    std::cout
        << "Packet Type  : "
        << static_cast<int>(packet.packetType)
        << std::endl;

    std::cout
        << "Temperature  : "
        << packet.data.temperature
        << " C"
        << std::endl;

    std::cout
        << "Humidity     : "
        << packet.data.humidity
        << " %"
        << std::endl;

    std::cout
        << "Battery      : "
        << packet.data.battery
        << " %"
        << std::endl;

    std::cout
        << "CRC          : "
        << static_cast<int>(packet.crc)
        << std::endl;

    std::cout
        << "-----------------------------"
        << std::endl;
}