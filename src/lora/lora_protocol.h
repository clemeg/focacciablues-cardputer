#pragma once

#include "../types.h"
#include "../config.h"
#include <cstdint>
#include <cstring>

// =============================================================================
// Custom Protocol Wire Format (compact binary)
// =============================================================================
// [0]     Magic: 0xCA
// [1]     Version: 0x01
// [2]     Type: MSG_SOS, MSG_BEACON, MSG_TEXT, MSG_ACK, MSG_SOS_CANCEL
// [3-6]   Device ID (uint32_t LE)
// [7-10]  Latitude (int32_t, *1e7)
// [11-14] Longitude (int32_t, *1e7)
// [15-16] Altitude (int16_t, meters)
// [17]    Battery %
// [18-21] Timestamp (uint32_t, unix epoch)
// [22-25] Fix age (uint32_t, ms)
// [26]    Text length (0-64)
// [27..N] Text payload
// [N+1,N+2] CRC16
// =============================================================================

#define PROTOCOL_HEADER_SIZE  27
#define PROTOCOL_MAX_PACKET   (PROTOCOL_HEADER_SIZE + MAX_TEXT_LENGTH + 2)

class LoRaProtocol {
public:
    // Encode a LoRaMessage into a binary buffer. Returns packet length.
    static size_t encode(const LoRaMessage& msg, uint8_t* buf, size_t bufSize);

    // Decode a binary buffer into a LoRaMessage. Returns true on success.
    static bool decode(const uint8_t* buf, size_t len, LoRaMessage& msg);

    // Encode as Meshtastic-compatible position packet (simplified)
    static size_t encodeMeshtastic(const LoRaMessage& msg, uint8_t* buf, size_t bufSize);

private:
    static uint16_t crc16(const uint8_t* data, size_t len);
    static void writeU32(uint8_t* buf, uint32_t val);
    static void writeI32(uint8_t* buf, int32_t val);
    static void writeI16(uint8_t* buf, int16_t val);
    static uint32_t readU32(const uint8_t* buf);
    static int32_t readI32(const uint8_t* buf);
    static int16_t readI16(const uint8_t* buf);
};
