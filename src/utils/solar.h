#pragma once
#include <cmath>
#include <cstdint>

// Solar position calculator — sunrise, sunset, time until sunset
// Based on NOAA solar calculator algorithm

struct SolarTimes {
    float sunriseHour;  // UTC hours (e.g. 5.5 = 05:30)
    float sunsetHour;   // UTC hours (e.g. 19.75 = 19:45)
    bool valid;         // false if polar day/night
};

inline SolarTimes calcSunriseSunset(double lat, double lon, int year, int month, int day) {
    SolarTimes result = {0, 0, false};

    // Julian day
    int a = (14 - month) / 12;
    int y = year + 4800 - a;
    int m = month + 12 * a - 3;
    double jd = day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
    double jdn = jd - 2451545.0; // days since J2000

    // Solar mean anomaly
    double M = fmod(357.5291 + 0.98560028 * jdn, 360.0);
    double Mrad = M * M_PI / 180.0;

    // Equation of center
    double C = 1.9148 * sin(Mrad) + 0.02 * sin(2 * Mrad) + 0.0003 * sin(3 * Mrad);

    // Ecliptic longitude
    double lambda = fmod(M + C + 180.0 + 102.9372, 360.0);
    double lambdaRad = lambda * M_PI / 180.0;

    // Solar declination
    double sinDec = sin(lambdaRad) * sin(23.4393 * M_PI / 180.0);
    double dec = asin(sinDec);

    // Hour angle
    double latRad = lat * M_PI / 180.0;
    double cosHA = (sin(-0.8333 * M_PI / 180.0) - sin(latRad) * sinDec) /
                   (cos(latRad) * cos(dec));

    if (cosHA < -1.0 || cosHA > 1.0) {
        // Polar day or night
        return result;
    }

    double HA = acos(cosHA) * 180.0 / M_PI;

    // Solar transit (noon)
    double Jt = 2451545.0 + jdn + 0.0009 - lon / 360.0;
    double n = round(Jt - 2451545.0 - 0.0009);
    double Js = 2451545.0 + n + 0.0009 + lon / 360.0;

    // Equation of time approximation
    double eqTime = -7.655 * sin(Mrad) + 9.873 * sin(2 * lambdaRad + 3.5932);
    double solarNoon = 12.0 - lon / 15.0 - eqTime / 60.0;

    result.sunriseHour = solarNoon - HA / 15.0;
    result.sunsetHour = solarNoon + HA / 15.0;
    result.valid = true;

    return result;
}

// Format hours as "HH:MM"
inline void formatHourMin(float hours, char* buf, int bufSize) {
    // Wrap to 0-24
    while (hours < 0) hours += 24.0f;
    while (hours >= 24) hours -= 24.0f;
    int h = (int)hours;
    int m = (int)((hours - h) * 60);
    snprintf(buf, bufSize, "%02d:%02d", h, m);
}

// Get minutes until sunset (negative = after sunset)
inline int minutesUntilSunset(float sunsetHour, int currentHour, int currentMin) {
    float currentDecimal = currentHour + currentMin / 60.0f;
    return (int)((sunsetHour - currentDecimal) * 60);
}
