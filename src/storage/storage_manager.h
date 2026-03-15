#pragma once

#include "../types.h"
#include <Preferences.h>

class StorageManager {
public:
    void begin();

    // Settings persistence
    void loadSettings(AppSettings& settings);
    void saveSettings(const AppSettings& settings);

    // Generate device ID from ESP32 MAC address
    uint32_t generateDeviceId();

    // GPX track logging to SD card
    bool beginTrackLog(const char* filename);
    void logTrackPoint(double lat, double lon, double alt, const char* time);
    void endTrackLog();
    bool isLogging() { return _logging; }

private:
    Preferences _prefs;
    bool _logging = false;
    bool _sdAvailable = false;
};
