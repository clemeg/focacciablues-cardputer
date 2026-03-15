#include "lora_manager.h"

bool LoRaManager::begin() {
    _spi.begin(LORA_SCK_PIN, LORA_MISO_PIN, LORA_MOSI_PIN, LORA_NSS_PIN);

    _radio = new SX1262(new Module(LORA_NSS_PIN, LORA_IRQ_PIN, LORA_RST_PIN,
                                    LORA_BUSY_PIN, _spi));

    Serial.print("[LORA] Initializing SX1262... ");
    int16_t state = _radio->begin(
        LORA_FREQUENCY,
        LORA_BANDWIDTH,
        LORA_SF_NORMAL,
        LORA_CODING_RATE,
        LORA_SYNC_WORD,
        LORA_TX_POWER,
        LORA_PREAMBLE_LEN
    );

    if (state == RADIOLIB_ERR_NONE) {
        Serial.println("OK");
        _radio->setDio2AsRfSwitch(true);
        _radio->setCurrentLimit(140.0);
        _initialized = true;
    } else {
        Serial.printf("FAILED (code %d)\n", state);
        _initialized = false;
    }

    return _initialized;
}

bool LoRaManager::send(const uint8_t* data, size_t len) {
    if (!_initialized) return false;

    int16_t state = _radio->transmit(const_cast<uint8_t*>(data), len);
    if (state == RADIOLIB_ERR_NONE) {
        Serial.printf("[LORA] TX OK (%d bytes)\n", len);
        return true;
    }
    Serial.printf("[LORA] TX failed (code %d)\n", state);
    return false;
}

bool LoRaManager::receive(uint8_t* data, size_t maxLen, size_t& receivedLen) {
    if (!_initialized) return false;

    int16_t state = _radio->receive(data, maxLen);
    if (state == RADIOLIB_ERR_NONE) {
        receivedLen = _radio->getPacketLength();
        _lastRSSI = _radio->getRSSI();
        _lastSNR = _radio->getSNR();
        Serial.printf("[LORA] RX OK (%d bytes, RSSI: %d, SNR: %.1f)\n",
                      receivedLen, _lastRSSI, _lastSNR);
        return true;
    }
    return false;
}

void LoRaManager::configureSOS() {
    if (!_initialized) return;
    _radio->setSpreadingFactor(LORA_SF_SOS);
    _radio->setBandwidth(LORA_BANDWIDTH);
    Serial.println("[LORA] Configured for SOS (SF12)");
}

void LoRaManager::configureNormal() {
    if (!_initialized) return;
    _radio->setSpreadingFactor(LORA_SF_NORMAL);
    _radio->setBandwidth(LORA_BANDWIDTH);
    Serial.println("[LORA] Configured for normal (SF7)");
}

void LoRaManager::configure(float freq, float bw, uint8_t sf) {
    if (!_initialized) return;
    _radio->setFrequency(freq);
    _radio->setBandwidth(bw);
    _radio->setSpreadingFactor(sf);
    Serial.printf("[LORA] Configured: %.1f MHz, BW %.0f, SF%d\n", freq, bw, sf);
}

int16_t LoRaManager::getLastRSSI() { return _lastRSSI; }
float LoRaManager::getLastSNR() { return _lastSNR; }
