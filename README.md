# Embedded Telemetry Gateway

A C++17 based embedded telemetry gateway that receives sensor data from multiple simulated devices over TCP, validates packets using CRC, and processes telemetry using a multithreaded producer-consumer architecture with a thread-safe ring buffer.

## Project Overview

This project simulates an embedded device telemetry system.

Multiple embedded-device simulators generate:

- Temperature
- Humidity
- Battery level
- Device ID

The data is packed into a custom binary telemetry packet and transmitted to a central gateway using TCP.

The gateway:

1. Accepts multiple TCP connections.
2. Creates a dedicated network thread for each device.
3. Receives telemetry packets.
4. Validates packet integrity using CRC.
5. Places valid packets into a thread-safe ring buffer.
6. A processing thread consumes packets from the buffer.
7. Performance statistics are collected.

## Architecture

```text
             Embedded Device 1
                    |
                    | TCP
                    |
             Embedded Device 2
                    |
                    | TCP
                    |
             Embedded Device 3
                    |
                    | TCP
                    v
        +------------------------+
        |   Multithreaded        |
        |   TCP Gateway          |
        +-----------+------------+
                    |
                    v
        +------------------------+
        | Packet Deserialization |
        +-----------+------------+
                    |
                    v
             CRC Validation
               /        \
             PASS        FAIL
              |            |
              v            v
        Ring Buffer      Reject
              |
              v
       Processing Thread
              |
              v
       Telemetry Data
              |
              v
       Performance Stats