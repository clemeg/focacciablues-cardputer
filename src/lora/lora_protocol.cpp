#include "lora_protocol.h"

size_t LoRaProtocol::encode(const LoRaMessage& msg, uint8_t* buf, size_t bufSize) {
    uint8_t textLen = strnlen(msg.text, MAX_TEXT_LENGTH);
    size_t totalLen = PROTOCOL_HEADER_SIZE + textLen + 2; // +2 for CRC
    if (totalLen > bufSize) return 0;

    buf[0] = PROTOCOL_MAGIC;
    buf[1] = PROTOCOL_VERSION;
    buf[2] = msg.type;
    writeU32(&buf[3], msg.deviceId);
    writeI32(&buf[7], (int32_t)(msg.lat * 1e7));
    writeI32(&buf[11], (int32_t)(msg.lon * 1e7));
    writeI16(&buf[15], (int16_t)msg.altitude);
    buf[17] = msg.battery;
    writeU32(&buf[18], msg.timestamp);
    writeU32(&buf[22], msg.fixAgeMs);
    buf[26] = textLen;

    if (textLen > 0) {
        memcpy(&buf[27], msg.text, textLen);
    }

    uint16_t crc = crc16(buf, PROTOCOL_HEADER_SIZE + textLen);
    buf[PROTOCOL_HEADER_SIZE + textLen] = crc & 0xFF;
    buf[PROTOCOL_HEADER_SIZE + textLen + 1] = (crc >> 8) & 0xFF;

    return totalLen;
}

bool LoRaProtocol::decode(const uint8_t* buf, size_t len, LoRaMessage& msg) {
    if (len < PROTOCOL_HEADER_SIZE + 2) return false;
    if (buf[0] != PROTOCOL_MAGIC) return false;
    if (buf[1] != PROTOCOL_VERSION) return false;

    uint8_t textLen = buf[26];
    if (textLen > MAX_TEXT_LENGTH) return false;

    size_t expectedLen = PROTOCOL_HEADER_SIZE + textLen + 2;
    if (len < expectedLen) return false;

    // Verify CRC
    uint16_t expectedCrc = crc16(buf, PROTOCOL_HEADER_SIZE + textLen);
    uint16_t receivedCrc = buf[PROTOCOL_HEADER_SIZE + textLen] |
                           (buf[PROTOCOL_HEADER_SIZE + textLen + 1] << 8);
    if (expectedCrc != receivedCrc) return false;

    msg.type = buf[2];
    msg.deviceId = readU32(&buf[3]);
    msg.lat = readI32(&buf[7]) / 1e7;
    msg.lon = readI32(&buf[11]) / 1e7;
    msg.altitude = readI16(&buf[15]);
    msg.battery = buf[17];
    msg.timestamp = readU32(&buf[18]);
    msg.fixAgeMs = readU32(&buf[22]);

    memset(msg.text, 0, sizeof(msg.text));
    if (textLen > 0) {
        memcpy(msg.text, &buf[27], textLen);
    }

    return true;
}

size_t LoRaProtocol::encodeMeshtastic(const LoRaMessage& msg, uint8_t* buf, size_t bufSize) {
    // Simplified Meshtastic-compatible position packet
    // This encodes a minimal Meshtastic-like frame that can be decoded
    // by Meshtastic devices on the same channel.
    // Full Meshtastic uses protobuf - this is a simplified version.

    // For now, encode as our custom protocol with a different magic byte
    // to indicate Meshtastic-compatible mode. A full implementation would
    // use actual protobuf encoding matching Meshtastic's wire format.
    // TODO: Implement actual Meshtastic protobuf encoding

    if (bufSize < 32) return 0;

    // Simplified: use custom protocol with marker
    buf[0] = 0xCB; // Meshtastic marker
    buf[1] = 0x01;
    buf[2] = msg.type;
    writeU32(&buf[3], msg.deviceId);
    writeI32(&buf[7], (int32_t)(msg.lat * 1e7));
    writeI32(&buf[11], (int32_t)(msg.lon * 1e7));
    writeI16(&buf[15], (int16_t)msg.altitude);
    buf[17] = msg.battery;
    writeU32(&buf[18], msg.timestamp);

    uint16_t crc = crc16(buf, 22);
    buf[22] = crc & 0xFF;
    buf[23] = (crc >> 8) & 0xFF;

    return 24;
}

// CRC-16/CCITT-FALSE
uint16_t LoRaProtocol::crc16(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000)
                crc = (crc << 1) ^ 0x1021;
            else
                crc <<= 1;
        }
    }
    return crc;
}

void LoRaProtocol::writeU32(uint8_t* buf, uint32_t val) {
    buf[0] = val & 0xFF;
    buf[1] = (val >> 8) & 0xFF;
    buf[2] = (val >> 16) & 0xFF;
    buf[3] = (val >> 24) & 0xFF;
}

void LoRaProtocol::writeI32(uint8_t* buf, int32_t val) {
    writeU32(buf, (uint32_t)val);
}

void LoRaProtocol::writeI16(uint8_t* buf, int16_t val) {
    buf[0] = val & 0xFF;
    buf[1] = (val >> 8) & 0xFF;
}

uint32_t LoRaProtocol::readU32(const uint8_t* buf) {
    return buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24);
}

int32_t LoRaProtocol::readI32(const uint8_t* buf) {
    return (int32_t)readU32(buf);
}

int16_t LoRaProtocol::readI16(const uint8_t* buf) {
    return (int16_t)(buf[0] | (buf[1] << 8));
}
