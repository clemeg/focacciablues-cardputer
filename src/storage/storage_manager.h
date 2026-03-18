#pragma once

#include "../types.h"
#include <Preferences.h>

class SPIClass; // forward declare for shared SPI

// Max nearby cities loaded from SD into RAM
#define MAX_SD_CITIES 500

class StorageManager {
public:
    void begin();
    bool isSdAvailable() { return _sdAvailable; }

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

    // SD init with shared SPI bus (same bus as LoRa: CLK=40, MISO=39, MOSI=14)
    void initSd(SPIClass& sharedSpi);

    // SD folder management
    void initSdFolders();

    // List GPX track files from SD
    struct TrackFile {
        char name[32];
        uint32_t size;
    };
    int listTrackFiles(TrackFile* out, int maxFiles);

    // SD-based city loading
    // Load cities near (lat,lon) within ±range degrees from SD
    int loadNearbyCities(float lat, float lon, float rangeDeg);
    // Get loaded city buffer
    const MapCity* getSdCities() const { return _sdCities; }
    int getSdCityCount() const { return _sdCityCount; }

private:
    Preferences _prefs;
    bool _logging = false;
    bool _sdAvailable = false;
    bool _sdFoldersReady = false;

    // Nearby cities loaded from SD
    MapCity _sdCities[MAX_SD_CITIES];
    int _sdCityCount = 0;
    float _lastLoadLat = 999;
    float _lastLoadLon = 999;
};
