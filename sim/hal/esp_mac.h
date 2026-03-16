#pragma once

#include <cstdint>
#include <cstdlib>

#define ESP_MAC_WIFI_STA 0

static inline int esp_read_mac(uint8_t* mac, int) {
    // Generate a deterministic fake MAC
    mac[0] = 0xDE; mac[1] = 0xAD;
    mac[2] = 0xBE; mac[3] = 0xEF;
    mac[4] = 0xCA; mac[5] = 0xFE;
    return 0;
}
