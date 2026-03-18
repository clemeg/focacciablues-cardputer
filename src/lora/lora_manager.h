#pragma once

#include <RadioLib.h>
#include <SPI.h>
#include "../types.h"
#include "../config.h"

class LoRaManager {
public:
    bool begin();
    bool send(const uint8_t* data, size_t len);
    bool receive(uint8_t* data, size_t maxLen, size_t& receivedLen);
    bool isInitialized() { return _initialized; }

    // Non-blocking receive management
    void startReceive();

    // Configure for SOS (SF12) or normal (SF7)
    void configureSOS();
    void configureNormal();
    void configure(float freq, float bw, uint8_t sf);

    int16_t getLastRSSI();
    float getLastSNR();

    // Expose SPI bus for SD card sharing (same pins: CLK=40, MOSI=14, MISO=39)
    SPIClass& getSpi() { return _spi; }

private:
    SPIClass _spi{HSPI};
    SX1262* _radio = nullptr;
    bool _initialized = false;
    bool _receivingMode = false;
    int16_t _lastRSSI = 0;
    float _lastSNR = 0.0;
};
