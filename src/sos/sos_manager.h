#pragma once

#include "../types.h"
#include "../config.h"
#include "../lora/lora_manager.h"
#include "../lora/lora_protocol.h"
#include "../gps/gps_manager.h"

class SosManager {
public:
    void begin(LoRaManager* lora, GpsManager* gps, uint32_t deviceId,
               const char* deviceName = "SOS");
    void update(); // call every loop iteration

    SosState getState() { return _state; }
    int getCountdownSeconds();
    uint32_t getLastBroadcastAge(); // ms since last broadcast
    bool hasAck() { return _ackReceived; }

    // Input events
    void onActivatePressed();   // Called when Fn+S held for 3s
    void onCancelPressed();     // Called when Fn+C held for 3s

    // Called when ACK received from another device
    void onAckReceived();

    // Check and handle incoming SOS ACK
    void processIncoming(const LoRaMessage& msg);

private:
    SosState _state = SOS_IDLE;
    LoRaManager* _lora = nullptr;
    GpsManager* _gps = nullptr;
    uint32_t _deviceId = 0;
    char _deviceName[12] = "SOS";

    uint32_t _countdownStartMs = 0;
    uint32_t _lastBroadcastMs = 0;
    bool _ackReceived = false;
    bool _wasSosConfig = false; // track if LoRa is in SOS config

    void broadcast();
};
