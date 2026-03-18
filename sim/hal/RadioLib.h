#pragma once

// RadioLib mock for native simulator

#include "Arduino.h"
#include <cstdint>
#include <cstddef>

#define RADIOLIB_ERR_NONE 0
#define RADIOLIB_ERR_RX_TIMEOUT -6

class SPIClass;

class Module {
public:
    template<typename... Args>
    Module(Args...) {}
};

class SX1262 {
public:
    SX1262(Module*) {}

    int16_t begin(float, float, uint8_t, uint8_t, uint8_t, int8_t, uint16_t) {
        return RADIOLIB_ERR_NONE;
    }

    int16_t transmit(uint8_t*, size_t) { return RADIOLIB_ERR_NONE; }
    int16_t receive(uint8_t*, size_t) { return RADIOLIB_ERR_RX_TIMEOUT; }
    int16_t startReceive() { return RADIOLIB_ERR_NONE; }
    int16_t readData(uint8_t*, size_t) { return RADIOLIB_ERR_RX_TIMEOUT; }

    void setDio2AsRfSwitch(bool) {}
    void setCurrentLimit(float) {}
    void setDio1Action(void(*)()) {}
    int16_t setSpreadingFactor(uint8_t) { return 0; }
    int16_t setBandwidth(float) { return 0; }
    int16_t setFrequency(float) { return 0; }

    size_t getPacketLength() { return 0; }
    int16_t getRSSI() { return -60; }
    float getSNR() { return 10.0; }
};

#define HSPI 2
