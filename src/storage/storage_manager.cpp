#include "storage_manager.h"
#include "../config.h"
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <esp_mac.h>

static File gpxFile;

static const char* SD_ROOT = "/cardputer-sos";
static const char* CITY_DIR = "/cardputer-sos/cities";
static const char* CITY_FILE = "/cardputer-sos/cities/cities.bin";
static const char* TRACK_DIR = "/cardputer-sos/tracks";

void StorageManager::begin() {
    // SD init is deferred to initSd() — must be called after LoRa SPI setup
    // because SD and LoRa share the same SPI bus (CLK=40, MOSI=14, MISO=39)
}

void StorageManager::initSd(SPIClass& sharedSpi) {
    // SD card uses CS=12 on the same SPI bus as LoRa (CS=5)
    _sdAvailable = SD.begin(12, sharedSpi, 4000000);
    if (_sdAvailable) {
        Serial.println("[STORAGE] SD card initialized (shared SPI bus)");
        initSdFolders();
    } else {
        Serial.println("[STORAGE] SD card not available");
    }
}

void StorageManager::initSdFolders() {
    if (!_sdAvailable || _sdFoldersReady) return;

    if (!SD.exists(SD_ROOT)) SD.mkdir(SD_ROOT);
    if (!SD.exists(CITY_DIR)) SD.mkdir(CITY_DIR);
    if (!SD.exists(TRACK_DIR)) SD.mkdir(TRACK_DIR);

    _sdFoldersReady = true;

    if (SD.exists(CITY_FILE)) {
        File f = SD.open(CITY_FILE, FILE_READ);
        if (f) {
            Serial.printf("[STORAGE] City file found: %u bytes\n", f.size());
            f.close();
        }
    } else {
        Serial.println("[STORAGE] No city file on SD — place cities.bin in /cardputer-sos/cities/");
    }
}

int StorageManager::listTrackFiles(TrackFile* out, int maxFiles) {
    if (!_sdAvailable) return 0;

    File dir = SD.open(TRACK_DIR);
    if (!dir) return 0;

    int count = 0;
    File entry;
    while ((entry = dir.openNextFile()) && count < maxFiles) {
        const char* name = entry.name();
        // Only list .gpx files
        int len = strlen(name);
        if (len > 4 && strcasecmp(name + len - 4, ".gpx") == 0) {
            strncpy(out[count].name, name, sizeof(out[count].name) - 1);
            out[count].name[sizeof(out[count].name) - 1] = '\0';
            out[count].size = entry.size();
            count++;
        }
        entry.close();
    }
    dir.close();
    return count;
}

int StorageManager::loadNearbyCities(float lat, float lon, float rangeDeg) {
    if (!_sdAvailable) return 0;

    // Skip reload if position hasn't changed much (within 0.3° of last load)
    float dlat = lat - _lastLoadLat;
    float dlon = lon - _lastLoadLon;
    if (dlat * dlat + dlon * dlon < 0.09f && _sdCityCount > 0) {
        return _sdCityCount; // Already loaded for this area
    }

    File f = SD.open(CITY_FILE, FILE_READ);
    if (!f) return 0;

    // Read header: uint32_t city count
    uint32_t totalCities = 0;
    if (f.read((uint8_t*)&totalCities, 4) != 4) {
        f.close();
        return 0;
    }

    // Convert range to int16 scale for fast comparison
    int16_t latMin = (int16_t)((lat - rangeDeg) * 100);
    int16_t latMax = (int16_t)((lat + rangeDeg) * 100);
    int16_t lonMin = (int16_t)((lon - rangeDeg) * 100);
    int16_t lonMax = (int16_t)((lon + rangeDeg) * 100);

    _sdCityCount = 0;

    // Scan through all cities, collect those within range
    // Each record is 16 bytes: int16_t lat, int16_t lon, char[12] name
    uint8_t record[16];
    for (uint32_t i = 0; i < totalCities && _sdCityCount < MAX_SD_CITIES; i++) {
        if (f.read(record, 16) != 16) break;

        int16_t clat = (int16_t)(record[0] | (record[1] << 8));
        int16_t clon = (int16_t)(record[2] | (record[3] << 8));

        if (clat >= latMin && clat <= latMax && clon >= lonMin && clon <= lonMax) {
            _sdCities[_sdCityCount].lat10 = clat;
            _sdCities[_sdCityCount].lon10 = clon;
            memcpy(_sdCities[_sdCityCount].name, &record[4], 12);
            _sdCityCount++;
        }
    }

    f.close();
    _lastLoadLat = lat;
    _lastLoadLon = lon;

    Serial.printf("[STORAGE] Loaded %d nearby cities (%.1f,%.1f ±%.1f°)\n",
                  _sdCityCount, lat, lon, rangeDeg);
    return _sdCityCount;
}

uint32_t StorageManager::generateDeviceId() {
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    uint32_t id = ((uint32_t)mac[2] << 24) | ((uint32_t)mac[3] << 16) |
                  ((uint32_t)mac[4] << 8) | mac[5];
    Serial.printf("[STORAGE] Device ID: %08X\n", id);
    return id;
}

void StorageManager::loadSettings(AppSettings& settings) {
    _prefs.begin(SETTINGS_NAMESPACE, true);

    settings.language = (Language)_prefs.getUChar("lang", LANG_EN);
    settings.loraFrequency = _prefs.getFloat("loraFreq", 868.0);
    settings.loraSF = _prefs.getUChar("loraSF", 7);
    settings.loraBW = _prefs.getFloat("loraBW", 125.0);
    settings.meshtasticMode = _prefs.getBool("meshMode", false);
    settings.beaconEnabled = _prefs.getBool("beacon", false);
    settings.beaconIntervalMs = _prefs.getUInt("beaconInt", 60000);
    settings.deviceId = _prefs.getUInt("devId", 0);
    settings.screenTimeoutSec = _prefs.getUShort("scrTimeout", 0);
    settings.gpsTrackIntervalSec = _prefs.getUShort("gpsInt", 5);

    // Device name
    size_t nameLen = _prefs.getString("devName", settings.deviceName, sizeof(settings.deviceName));
    if (nameLen == 0) {
        strncpy(settings.deviceName, "Cardputer", sizeof(settings.deviceName));
    }

    _prefs.end();

    if (settings.deviceId == 0) {
        settings.deviceId = generateDeviceId();
        saveSettings(settings);
    }

    Serial.println("[STORAGE] Settings loaded");
}

void StorageManager::saveSettings(const AppSettings& settings) {
    _prefs.begin(SETTINGS_NAMESPACE, false);

    _prefs.putUChar("lang", settings.language);
    _prefs.putFloat("loraFreq", settings.loraFrequency);
    _prefs.putUChar("loraSF", settings.loraSF);
    _prefs.putFloat("loraBW", settings.loraBW);
    _prefs.putBool("meshMode", settings.meshtasticMode);
    _prefs.putBool("beacon", settings.beaconEnabled);
    _prefs.putUInt("beaconInt", settings.beaconIntervalMs);
    _prefs.putUInt("devId", settings.deviceId);
    _prefs.putUShort("scrTimeout", settings.screenTimeoutSec);
    _prefs.putUShort("gpsInt", settings.gpsTrackIntervalSec);
    _prefs.putString("devName", settings.deviceName);

    _prefs.end();
    Serial.println("[STORAGE] Settings saved");
}

bool StorageManager::beginTrackLog(const char* filename) {
    if (!_sdAvailable) return false;

    char fullpath[64];
    snprintf(fullpath, sizeof(fullpath), "%s/%s", TRACK_DIR, filename);

    gpxFile = SD.open(fullpath, FILE_WRITE);
    if (!gpxFile) return false;

    gpxFile.println("<?xml version=\"1.0\" encoding=\"UTF-8\"?>");
    gpxFile.println("<gpx version=\"1.1\" creator=\"CardputerSOS\">");
    gpxFile.println("  <trk>");
    gpxFile.println("    <name>Track</name>");
    gpxFile.println("    <trkseg>");
    gpxFile.flush();

    _logging = true;
    Serial.printf("[STORAGE] Track logging to %s\n", fullpath);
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
