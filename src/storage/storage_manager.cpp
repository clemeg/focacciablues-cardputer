#include "storage_manager.h"
#include "../config.h"
#include <Arduino.h>
#include <SD.h>
#include <esp_mac.h>

static File gpxFile;

void StorageManager::begin() {
    // Try to init SD card
    _sdAvailable = SD.begin();
    if (_sdAvailable) {
        Serial.println("[STORAGE] SD card initialized");
    } else {
        Serial.println("[STORAGE] SD card not available");
    }
}

uint32_t StorageManager::generateDeviceId() {
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    // Use last 4 bytes of MAC as device ID
    uint32_t id = ((uint32_t)mac[2] << 24) | ((uint32_t)mac[3] << 16) |
                  ((uint32_t)mac[4] << 8) | mac[5];
    Serial.printf("[STORAGE] Device ID: %08X\n", id);
    return id;
}

void StorageManager::loadSettings(AppSettings& settings) {
    _prefs.begin(SETTINGS_NAMESPACE, true); // read-only

    settings.language = (Language)_prefs.getUChar("lang", LANG_EN);
    settings.loraFrequency = _prefs.getFloat("loraFreq", 868.0);
    settings.loraSF = _prefs.getUChar("loraSF", 7);
    settings.loraBW = _prefs.getFloat("loraBW", 125.0);
    settings.meshtasticMode = _prefs.getBool("meshMode", false);
    settings.beaconEnabled = _prefs.getBool("beacon", false);
    settings.beaconIntervalMs = _prefs.getUInt("beaconInt", 60000);
    settings.deviceId = _prefs.getUInt("devId", 0);

    _prefs.end();

    // Generate device ID if not set
    if (settings.deviceId == 0) {
        settings.deviceId = generateDeviceId();
        saveSettings(settings);
    }

    Serial.println("[STORAGE] Settings loaded");
}

void StorageManager::saveSettings(const AppSettings& settings) {
    _prefs.begin(SETTINGS_NAMESPACE, false); // read-write

    _prefs.putUChar("lang", settings.language);
    _prefs.putFloat("loraFreq", settings.loraFrequency);
    _prefs.putUChar("loraSF", settings.loraSF);
    _prefs.putFloat("loraBW", settings.loraBW);
    _prefs.putBool("meshMode", settings.meshtasticMode);
    _prefs.putBool("beacon", settings.beaconEnabled);
    _prefs.putUInt("beaconInt", settings.beaconIntervalMs);
    _prefs.putUInt("devId", settings.deviceId);

    _prefs.end();
    Serial.println("[STORAGE] Settings saved");
}

bool StorageManager::beginTrackLog(const char* filename) {
    if (!_sdAvailable) return false;

    gpxFile = SD.open(filename, FILE_WRITE);
    if (!gpxFile) return false;

    // Write GPX header
    gpxFile.println("<?xml version=\"1.0\" encoding=\"UTF-8\"?>");
    gpxFile.println("<gpx version=\"1.1\" creator=\"CardputerSOS\">");
    gpxFile.println("  <trk>");
    gpxFile.println("    <name>Track</name>");
    gpxFile.println("    <trkseg>");
    gpxFile.flush();

    _logging = true;
    Serial.printf("[STORAGE] Track logging to %s\n", filename);
    return true;
}

void StorageManager::logTrackPoint(double lat, double lon, double alt,
                                     const char* time) {
    if (!_logging || !gpxFile) return;

    gpxFile.printf("      <trkpt lat=\"%.7f\" lon=\"%.7f\">\n", lat, lon);
    gpxFile.printf("        <ele>%.1f</ele>\n", alt);
    if (time && time[0]) {
        gpxFile.printf("        <time>%s</time>\n", time);
    }
    gpxFile.println("      </trkpt>");
    gpxFile.flush();
}

void StorageManager::endTrackLog() {
    if (!_logging || !gpxFile) return;

    gpxFile.println("    </trkseg>");
    gpxFile.println("  </trk>");
    gpxFile.println("</gpx>");
    gpxFile.close();

    _logging = false;
    Serial.println("[STORAGE] Track logging stopped");
}
