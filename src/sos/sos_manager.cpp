#include "sos_manager.h"
#include <Arduino.h>

void SosManager::begin(LoRaManager* lora, GpsManager* gps, uint32_t deviceId) {
    _lora = lora;
    _gps = gps;
    _deviceId = deviceId;
    _state = SOS_IDLE;
    Serial.println("[SOS] Manager initialized");
}

void SosManager::update() {
    switch (_state) {
        case SOS_IDLE:
            if (_wasSosConfig) {
                _lora->configureNormal();
                _wasSosConfig = false;
            }
            break;

        case SOS_COUNTDOWN: {
            uint32_t elapsed = millis() - _countdownStartMs;
            if (elapsed >= SOS_COUNTDOWN_MS) {
                _state = SOS_ACTIVE;
                _lora->configureSOS();
                _wasSosConfig = true;
                _lastBroadcastMs = 0; // force immediate broadcast
                Serial.println("[SOS] ACTIVE - broadcasting!");
            }
            break;
        }

        case SOS_ACTIVE: {
            uint32_t now = millis();
            if (_lastBroadcastMs == 0 ||
                (now - _lastBroadcastMs >= SOS_BROADCAST_INTERVAL_MS)) {
                broadcast();
                _lastBroadcastMs = now;
            }
            break;
        }

        case SOS_CANCELLED:
            // Send cancellation message once, then go idle
            {
                GpsData gpsData;
                _gps->getGpsData(gpsData);

                LoRaMessage cancelMsg = {};
                cancelMsg.type = MSG_SOS_CANCEL;
                cancelMsg.deviceId = _deviceId;
                cancelMsg.lat = gpsData.lat;
                cancelMsg.lon = gpsData.lon;

                uint8_t buf[PROTOCOL_MAX_PACKET];
                size_t len = LoRaProtocol::encode(cancelMsg, buf, sizeof(buf));
                if (len > 0) _lora->send(buf, len);

                _state = SOS_IDLE;
                _ackReceived = false;
                Serial.println("[SOS] Cancelled");
            }
            break;
    }
}

void SosManager::onActivatePressed() {
    if (_state == SOS_IDLE) {
        _state = SOS_COUNTDOWN;
        _countdownStartMs = millis();
        _ackReceived = false;
        Serial.println("[SOS] Countdown started");
    }
}

void SosManager::onCancelPressed() {
    if (_state == SOS_COUNTDOWN) {
        _state = SOS_IDLE;
        Serial.println("[SOS] Countdown cancelled");
    } else if (_state == SOS_ACTIVE) {
        _state = SOS_CANCELLED;
    }
}

int SosManager::getCountdownSeconds() {
    if (_state != SOS_COUNTDOWN) return 0;
    uint32_t elapsed = millis() - _countdownStartMs;
    int remaining = (SOS_COUNTDOWN_MS - elapsed) / 1000;
    return max(0, remaining);
}

uint32_t SosManager::getLastBroadcastAge() {
    if (_lastBroadcastMs == 0) return 0;
    return millis() - _lastBroadcastMs;
}

void SosManager::onAckReceived() {
    _ackReceived = true;
    Serial.println("[SOS] ACK received from rescuer!");
}

void SosManager::processIncoming(const LoRaMessage& msg) {
    if (msg.type == MSG_ACK && _state == SOS_ACTIVE) {
        onAckReceived();
    }
}

void SosManager::broadcast() {
    GpsData gpsData;
    _gps->getGpsData(gpsData);

    LoRaMessage msg = {};
    msg.type = MSG_SOS;
    msg.deviceId = _deviceId;
    msg.lat = gpsData.lat;
    msg.lon = gpsData.lon;
    msg.altitude = gpsData.altitude;
    msg.battery = 100; // TODO: read actual battery level
    msg.timestamp = 0; // TODO: convert GPS time to unix timestamp
    msg.fixAgeMs = gpsData.fixAgeMs;
    strncpy(msg.text, "SOS", sizeof(msg.text));

    uint8_t buf[PROTOCOL_MAX_PACKET];
    size_t len = LoRaProtocol::encode(msg, buf, sizeof(buf));
    if (len > 0) {
        _lora->send(buf, len);
        Serial.printf("[SOS] Broadcast: %.6f, %.6f (fix age: %dms)\n",
                      gpsData.lat, gpsData.lon, gpsData.fixAgeMs);
    }
}
