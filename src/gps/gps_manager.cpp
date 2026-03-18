#include "gps_manager.h"
#include <Arduino.h>

static HardwareSerial GpsSerial(2);

void GpsManager::begin() {
    _mutex = xSemaphoreCreateMutex();
    GpsSerial.begin(GPS_BAUD_RATE, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
    Serial.println("[GPS] UART initialized");
}

void GpsManager::taskLoop() {
    while (true) {
        while (GpsSerial.available() > 0) {
            _gps.encode(GpsSerial.read());
        }

        if (_gps.location.isUpdated() || _gps.altitude.isUpdated() ||
            _gps.satellites.isUpdated()) {
            updateData();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void GpsManager::updateData() {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return;

    if (_gps.location.isValid()) {
        double newLat = _gps.location.lat();
        double newLon = _gps.location.lng();

        // Update trip odometer
        if (_data.hasFix && _prevLat != 0.0) {
            double dist = TinyGPSPlus::distanceBetween(
                _prevLat, _prevLon, newLat, newLon);
            if (dist > 2.0) { // ignore noise < 2m
                _data.totalDistance += dist / 1000.0;
                _prevLat = newLat;
                _prevLon = newLon;
            }
        } else {
            _prevLat = newLat;
            _prevLon = newLon;
        }

        _data.lat = newLat;
        _data.lon = newLon;
        _data.hasFix = true;
        _data.lastFixTime = millis();
        _data.fixAgeMs = 0;
    } else {
        if (_data.hasFix) {
            _data.fixAgeMs = millis() - _data.lastFixTime;
        }
    }

    _data.altitude = _gps.altitude.isValid() ? _gps.altitude.meters() : _data.altitude;
    _data.speed = _gps.speed.isValid() ? _gps.speed.kmph() : 0.0;
    _data.course = _gps.course.isValid() ? _gps.course.deg() : _data.course;
    _data.satellites = _gps.satellites.isValid() ? _gps.satellites.value() : 0;
    _data.hdop = _gps.hdop.isValid() ? (uint8_t)(_gps.hdop.hdop() * 10) : 99;

    if (_gps.time.isValid()) {
        snprintf(_data.utcTime, sizeof(_data.utcTime), "%02d:%02d:%02d",
                 _gps.time.hour(), _gps.time.minute(), _gps.time.second());
    }
    if (_gps.date.isValid()) {
        snprintf(_data.utcDate, sizeof(_data.utcDate), "%04d-%02d-%02d",
                 _gps.date.year(), _gps.date.month(), _gps.date.day());
    }

    // Add track point every 5 seconds if we have a fix
    if (_data.hasFix && (millis() - _lastTrackPointMs > 5000)) {
        addTrackPoint();
        _lastTrackPointMs = millis();
    }

    xSemaphoreGive(_mutex);
}

void GpsManager::addTrackPoint() {
    _track[_trackHead].lat = _data.lat;
    _track[_trackHead].lon = _data.lon;
    _track[_trackHead].altitude = _data.altitude;
    _track[_trackHead].speed = _data.speed;
    _track[_trackHead].timestamp = millis();
    _trackHead = (_trackHead + 1) % TRACK_BUFFER_SIZE;
    if (_trackCount < TRACK_BUFFER_SIZE) _trackCount++;
}

void GpsManager::getGpsData(GpsData& out) {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        // Update fixAge before copying
        if (_data.hasFix && _data.lastFixTime > 0) {
            _data.fixAgeMs = millis() - _data.lastFixTime;
        }
        out = _data;
        xSemaphoreGive(_mutex);
    }
}

void GpsManager::getTrackPoints(TrackPoint* out, int& count, int maxCount) {
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        count = min(_trackCount, maxCount);
        int start = (_trackHead - count + TRACK_BUFFER_SIZE) % TRACK_BUFFER_SIZE;
        for (int i = 0; i < count; i++) {
            out[i] = _track[(start + i) % TRACK_BUFFER_SIZE];
        }
        xSemaphoreGive(_mutex);
    }
}

int GpsManager::getTrackPointCount() {
    int c = 0;
    if (xSemaphoreTake(_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        c = _trackCount;
        xSemaphoreGive(_mutex);
    }
    return c;
}

void gpsTaskFunction(void* param) {
    GpsManager* gps = (GpsManager*)param;
    gps->taskLoop();
}
