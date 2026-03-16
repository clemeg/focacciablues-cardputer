#pragma once

// TinyGPSPlus mock for native simulator

#include "Arduino.h"
#include <cstdint>
#include <cmath>

// Stub GPS value classes
struct TinyGPSLocation {
    bool _valid = false;
    bool _updated = false;
    double _lat = 0.0, _lng = 0.0;

    bool isValid() const { return _valid; }
    bool isUpdated() const { return _updated; }
    double lat() const { return _lat; }
    double lng() const { return _lng; }
};

struct TinyGPSAltitude {
    bool _valid = false;
    bool _updated = false;
    double _meters = 0.0;

    bool isValid() const { return _valid; }
    bool isUpdated() const { return _updated; }
    double meters() const { return _meters; }
};

struct TinyGPSSpeed {
    bool _valid = false;
    double _kmph = 0.0;

    bool isValid() const { return _valid; }
    double kmph() const { return _kmph; }
};

struct TinyGPSCourse {
    bool _valid = false;
    double _deg = 0.0;

    bool isValid() const { return _valid; }
    double deg() const { return _deg; }
};

struct TinyGPSSatellites {
    bool _valid = false;
    bool _updated = false;
    uint32_t _value = 0;

    bool isValid() const { return _valid; }
    bool isUpdated() const { return _updated; }
    uint32_t value() const { return _value; }
};

struct TinyGPSHDOP {
    bool _valid = false;
    double _hdop = 99.0;

    bool isValid() const { return _valid; }
    double hdop() const { return _hdop; }
};

struct TinyGPSTime {
    bool _valid = false;
    uint8_t _hour = 0, _minute = 0, _second = 0;

    bool isValid() const { return _valid; }
    uint8_t hour() const { return _hour; }
    uint8_t minute() const { return _minute; }
    uint8_t second() const { return _second; }
};

struct TinyGPSDate {
    bool _valid = false;
    uint16_t _year = 2024;
    uint8_t _month = 1, _day = 1;

    bool isValid() const { return _valid; }
    uint16_t year() const { return _year; }
    uint8_t month() const { return _month; }
    uint8_t day() const { return _day; }
};

class TinyGPSPlus {
public:
    TinyGPSLocation location;
    TinyGPSAltitude altitude;
    TinyGPSSpeed speed;
    TinyGPSCourse course;
    TinyGPSSatellites satellites;
    TinyGPSHDOP hdop;
    TinyGPSTime time;
    TinyGPSDate date;

    bool encode(char) { return false; }

    static double distanceBetween(double lat1, double lon1, double lat2, double lon2) {
        // Haversine formula
        double R = 6371000.0;
        double dLat = (lat2 - lat1) * M_PI / 180.0;
        double dLon = (lon2 - lon1) * M_PI / 180.0;
        double a = sin(dLat / 2) * sin(dLat / 2) +
                   cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) *
                   sin(dLon / 2) * sin(dLon / 2);
        double c = 2 * atan2(sqrt(a), sqrt(1 - a));
        return R * c;
    }
};

// TinyGPSPlus.h is sometimes included as TinyGPS++.h
#define TinyGPSPlusH
