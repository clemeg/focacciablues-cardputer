#pragma once

#include <cstdint>

// =============================================================================
// GPS Data
// =============================================================================
struct GpsData {
    double lat = 0.0;
    double lon = 0.0;
    double altitude = 0.0;
    double speed = 0.0;        // km/h
    double course = 0.0;       // degrees
    uint8_t satellites = 0;
    uint8_t hdop = 99;         // *10 (e.g., 15 = 1.5)
    bool hasFix = false;
    uint32_t fixAgeMs = 0;     // ms since last valid fix
    uint32_t lastFixTime = 0;  // millis() of last fix
    char utcTime[9] = "00:00:00";
    char utcDate[11] = "0000-00-00";
    double totalDistance = 0.0; // km, trip odometer
};

// =============================================================================
// Track Point (for breadcrumb map)
// =============================================================================
struct TrackPoint {
    double lat;
    double lon;
    double altitude;    // meters
    double speed;       // km/h at this point
    uint32_t timestamp; // millis()
};

// =============================================================================
// LoRa Message
// =============================================================================
struct LoRaMessage {
    uint8_t type;           // MSG_SOS, MSG_BEACON, MSG_TEXT, MSG_ACK
    uint32_t deviceId;
    double lat;
    double lon;
    double altitude;
    uint8_t battery;        // percentage 0-100
    uint32_t timestamp;     // unix timestamp from GPS
    uint32_t fixAgeMs;      // how old the GPS fix is
    char text[64];
    int16_t rssi;           // reception RSSI
    float snr;              // reception SNR
    bool incoming;          // true = received, false = sent
};

// =============================================================================
// Waypoint POI Types
// =============================================================================
enum WaypointType : uint8_t {
    WP_WATER = 0,
    WP_RIVER,
    WP_GATE,
    WP_CAMP,
    WP_PARKING,
    WP_JUNCTION,
    WP_DANGER,
    WP_SHELTER,
    WP_VIEWPOINT,
    WP_RUINS,
    WP_BRIDGE,
    WP_FOOD,
    WP_TYPE_COUNT
};

struct Waypoint {
    double lat;
    double lon;
    double altitude;
    WaypointType type;
    uint32_t timestamp;  // millis() when placed
};

#define MAX_WAYPOINTS 50

// =============================================================================
// Map City (shared between firmware PROGMEM + SD loading)
// =============================================================================
struct MapCity {
    int16_t lat10;
    int16_t lon10;
    char name[12];
};

// =============================================================================
// Map Layer Visibility
// =============================================================================
struct MapLayers {
    bool coastlines = true;   // always on (PROGMEM)
    bool borders = true;      // SD: borders.bin
    bool states = false;      // SD: states.bin
    bool rivers = true;       // SD: rivers.bin
    bool lakes = true;        // SD: lakes.bin
    bool urban = false;       // SD: urban.bin
    bool cities = true;       // firmware + SD cities
    bool contours = false;    // SD: contours (future)
};

// =============================================================================
// Screens
// =============================================================================
enum Screen : uint8_t {
    SCREEN_DASHBOARD = 0,
    SCREEN_MAP,           // GPS trail map (original)
    SCREEN_ELEVATION,
    SCREEN_SATELLITES,
    SCREEN_LORA,
    SCREEN_SOS,
    SCREEN_WORLDMAP,      // Vector world map with zoom
    SCREEN_SETTINGS,
    SCREEN_HELP,
    SCREEN_COUNT
};

// =============================================================================
// SOS State
// =============================================================================
enum SosState : uint8_t {
    SOS_IDLE = 0,
    SOS_COUNTDOWN,   // 5s countdown, can still cancel
    SOS_ACTIVE,      // Broadcasting SOS
    SOS_CANCELLED
};

// =============================================================================
// Language
// =============================================================================
enum Language : uint8_t {
    LANG_EN = 0,
    LANG_IT
};

// =============================================================================
// App Settings (persisted)
// =============================================================================
struct AppSettings {
    Language language = LANG_EN;
    float loraFrequency = 868.0;
    uint8_t loraSF = 7;
    float loraBW = 125.0;
    bool meshtasticMode = false;
    bool beaconEnabled = false;
    uint32_t beaconIntervalMs = 60000;
    uint32_t deviceId = 0; // auto-generated from MAC
    uint16_t screenTimeoutSec = 0;     // 0 = never, else seconds
    uint16_t gpsTrackIntervalSec = 5;  // GPS track point interval in seconds
    char deviceName[12] = "Cardputer";  // Broadcast name (editable in settings)
};
