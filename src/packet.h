#ifndef PACKET_H
#define PACKET_H

#include <cstdint>
#include <vector>

// Sensor data carried by the packet
struct SensorData
{
    float temperature;
    float humidity;
    float battery;
};

// Complete telemetry packet
struct TelemetryPacket
{
    uint8_t startByte;
    uint8_t deviceId;
    uint8_t packetType;
    uint8_t payloadLength;

    SensorData data;

    uint8_t crc;
};

// Packet definitions
constexpr uint8_t PACKET_START = 0xAA;
constexpr uint8_t SENSOR_DATA = 0x01;

// CRC calculation
uint8_t calculateCRC(
    const std::vector<uint8_t>& data
);

// Create a telemetry packet
TelemetryPacket createPacket(
    uint8_t deviceId,
    float temperature,
    float humidity,
    float battery
);

// Convert packet into bytes
std::vector<uint8_t> serializePacket(
    const TelemetryPacket& packet
);

// Convert bytes back into packet
bool deserializePacket(
    const std::vector<uint8_t>& bytes,
    TelemetryPacket& packet
);

// Display packet information
void printPacket(
    const TelemetryPacket& packet
);

#endif