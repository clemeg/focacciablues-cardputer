#pragma once

#include <TinyGPSPlus.h>
#include "../types.h"
#include "../config.h"

class GpsManager {
public:
    void begin();
    void getGpsData(GpsData& out);
    void getTrackPoints(TrackPoint* out, int& count, int maxCount);
    int getTrackPointCount();

    // Called from FreeRTOS task - do not call from main loop
    void taskLoop();

private:
    TinyGPSPlus _gps;
    GpsData _data;
    TrackPoint _track[TRACK_BUFFER_SIZE];
    int _trackHead = 0;
    int _trackCount = 0;
    SemaphoreHandle_t _mutex = nullptr;

    double _prevLat = 0.0;
    double _prevLon = 0.0;
    uint32_t _lastTrackPointMs = 0;

    void updateData();
    void addTrackPoint();
};

// FreeRTOS task function
void gpsTaskFunction(void* param);
