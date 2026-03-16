// Simulated GPS Manager - generates a fake hiking path in the Dolomites
// Replaces src/gps/gps_manager.cpp for the native simulator

#include <Arduino.h>
#include "gps/gps_manager.h"
#include <cmath>
#include <cstdio>

// Simulated hiking path: Tre Cime di Lavaredo loop with varied terrain
// More waypoints for a richer simulation
static const struct { double lat; double lon; double alt; double spd; } hikePath[] = {
    // Parking area - flat start
    {46.6170, 12.2920, 2300, 1.0},
    {46.6175, 12.2930, 2305, 2.5},
    {46.6180, 12.2940, 2310, 3.5},
    // Gentle uphill approach
    {46.6185, 12.2950, 2320, 3.8},
    {46.6190, 12.2960, 2335, 3.5},
    {46.6195, 12.2970, 2350, 3.2},
    {46.6200, 12.2975, 2370, 2.8},
    // Steeper climb
    {46.6205, 12.2985, 2400, 2.2},
    {46.6208, 12.2995, 2430, 1.8},
    {46.6210, 12.3000, 2460, 1.5},
    {46.6212, 12.3010, 2490, 1.2},
    // Ridge - high point, slow
    {46.6215, 12.3020, 2520, 1.0},
    {46.6218, 12.3030, 2540, 1.5},
    {46.6220, 12.3040, 2550, 1.8},  // summit area
    {46.6218, 12.3050, 2545, 2.0},
    // Descent - faster
    {46.6215, 12.3060, 2520, 3.5},
    {46.6210, 12.3070, 2490, 4.2},
    {46.6205, 12.3080, 2460, 4.5},
    // Flat traverse
    {46.6200, 12.3090, 2445, 4.0},
    {46.6195, 12.3100, 2440, 3.8},
    {46.6190, 12.3110, 2435, 3.5},
    // Second climb
    {46.6188, 12.3120, 2450, 2.5},
    {46.6185, 12.3130, 2470, 2.0},
    {46.6183, 12.3140, 2500, 1.5},
    {46.6182, 12.3150, 2520, 1.2},
    // Second peak
    {46.6180, 12.3160, 2535, 1.0},
    {46.6178, 12.3170, 2530, 2.0},
    // Long descent back
    {46.6180, 12.3180, 2500, 3.5},
    {46.6183, 12.3185, 2470, 4.5},
    {46.6188, 12.3180, 2440, 5.0},
    {46.6193, 12.3170, 2410, 5.2},
    {46.6198, 12.3160, 2380, 4.8},
    {46.6203, 12.3150, 2350, 4.5},
    {46.6208, 12.3140, 2330, 4.0},
    // Valley floor - fast flat
    {46.6210, 12.3130, 2310, 4.5},
    {46.6208, 12.3120, 2305, 4.2},
    {46.6205, 12.3110, 2300, 3.8},
    {46.6200, 12.3100, 2298, 3.5},
    {46.6195, 12.3090, 2300, 3.2},
    // Return climb
    {46.6190, 12.3080, 2315, 2.5},
    {46.6188, 12.3070, 2330, 2.0},
};
static const int hikePathLen = sizeof(hikePath) / sizeof(hikePath[0]);

// Simulation state
static bool gGpsSimEnabled = true;
static uint32_t gLastUpdateMs = 0;
static int gPathIndex = 0;
static float gPathProgress = 0.0f;
static bool gPrePopulated = false;

// Global toggle (called from main sim loop)
extern "C" void simToggleGps() {
    gGpsSimEnabled = !gGpsSimEnabled;
    printf("[GPS-SIM] GPS fix simulation %s\n", gGpsSimEnabled ? "ON" : "OFF");
}

// Pre-populate is called from within a member function (getGpsData),
// so we use a member function wrapper
void GpsManager::updateData() {
    // Repurposed in sim: pre-populate track buffer with historical data
    int numPoints = 80;
    for (int p = 0; p < numPoints; p++) {
        float progress = (float)p / (float)numPoints;
        float pathPos = progress * (hikePathLen - 1);
        int i0 = (int)pathPos;
        int i1 = i0 + 1;
        if (i1 >= hikePathLen) i1 = hikePathLen - 1;
        float t = pathPos - i0;

        _data.lat = hikePath[i0].lat + (hikePath[i1].lat - hikePath[i0].lat) * t;
        _data.lon = hikePath[i0].lon + (hikePath[i1].lon - hikePath[i0].lon) * t;
        _data.altitude = hikePath[i0].alt + (hikePath[i1].alt - hikePath[i0].alt) * t;
        _data.speed = hikePath[i0].spd + (hikePath[i1].spd - hikePath[i0].spd) * t;
        _data.hasFix = true;
        addTrackPoint();
    }

    gPathIndex = hikePathLen - 2;
    gPathProgress = 0.5f;

    printf("[GPS-SIM] Pre-populated %d track points\n", numPoints);
}

void GpsManager::begin() {
    _mutex = xSemaphoreCreateMutex();
    printf("[GPS-SIM] Simulated GPS initialized (Tre Cime di Lavaredo loop)\n");
}

void GpsManager::taskLoop() {
    // Not used in simulator
}

void GpsManager::getGpsData(GpsData& out) {
    // Pre-populate on first call (uses updateData() as the wrapper)
    if (!gPrePopulated) {
        gPrePopulated = true;
        updateData(); // repurposed to pre-populate in sim
    }

    uint32_t now = millis();
    if (gGpsSimEnabled && (now - gLastUpdateMs > 500)) {
        gLastUpdateMs = now;

        // Advance along the path
        gPathProgress += 0.03f;
        if (gPathProgress >= 1.0f) {
            gPathProgress = 0.0f;
            gPathIndex = (gPathIndex + 1) % (hikePathLen - 1);
        }

        // Interpolate between waypoints
        int i0 = gPathIndex;
        int i1 = (gPathIndex + 1) % hikePathLen;
        float t = gPathProgress;

        _data.lat = hikePath[i0].lat + (hikePath[i1].lat - hikePath[i0].lat) * t;
        _data.lon = hikePath[i0].lon + (hikePath[i1].lon - hikePath[i0].lon) * t;
        _data.altitude = hikePath[i0].alt + (hikePath[i1].alt - hikePath[i0].alt) * t;

        // Speed from path data with some noise
        double baseSpeed = hikePath[i0].spd + (hikePath[i1].spd - hikePath[i0].spd) * t;
        _data.speed = baseSpeed + sin(now / 3000.0) * 0.3;
        if (_data.speed < 0.1) _data.speed = 0.1;

        // Compute heading
        double dLon = hikePath[i1].lon - hikePath[i0].lon;
        double dLat = hikePath[i1].lat - hikePath[i0].lat;
        _data.course = fmod(atan2(dLon, dLat) * 180.0 / M_PI + 360.0, 360.0);

        _data.hasFix = true;
        _data.lastFixTime = now;
        _data.fixAgeMs = 0;
        _data.satellites = 8 + (now / 3000) % 5;
        _data.hdop = 12 + (now / 7000) % 10;

        // Update time
        uint32_t simSeconds = now / 1000;
        snprintf(_data.utcTime, sizeof(_data.utcTime), "%02d:%02d:%02d",
                 (10 + simSeconds / 3600) % 24,
                 (30 + (simSeconds / 60) % 60) % 60,
                 simSeconds % 60);
        snprintf(_data.utcDate, sizeof(_data.utcDate), "2026-03-16");

        // Update distance
        if (_prevLat != 0.0) {
            double dist = TinyGPSPlus::distanceBetween(
                _prevLat, _prevLon, _data.lat, _data.lon);
            if (dist > 2.0) {
                _data.totalDistance += dist / 1000.0;
                _prevLat = _data.lat;
                _prevLon = _data.lon;
            }
        } else {
            _prevLat = _data.lat;
            _prevLon = _data.lon;
        }

        // Add track point every few updates
        static int trackCounter = 0;
        if (++trackCounter >= 6) {
            trackCounter = 0;
            addTrackPoint();
        }
    } else if (!gGpsSimEnabled) {
        _data.hasFix = false;
        if (_data.lastFixTime > 0) {
            _data.fixAgeMs = now - _data.lastFixTime;
        }
    }

    out = _data;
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

void GpsManager::getTrackPoints(TrackPoint* out, int& count, int maxCount) {
    count = min(_trackCount, maxCount);
    int start = (_trackHead - count + TRACK_BUFFER_SIZE) % TRACK_BUFFER_SIZE;
    for (int i = 0; i < count; i++) {
        out[i] = _track[(start + i) % TRACK_BUFFER_SIZE];
    }
}

int GpsManager::getTrackPointCount() {
    return _trackCount;
}

void gpsTaskFunction(void* param) {
    (void)param;
}
