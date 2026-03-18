#include "ui_manager.h"
#include "../i18n/strings.h"
#include "../storage/storage_manager.h"
#include <cmath>

#define TAB_BAR_H 10
#define MAP_AREA_Y(cy) ((cy) + TAB_BAR_H + 2)
#define MAP_AREA_H(ch) ((ch) - TAB_BAR_H - 16)

static void drawTabBar(DisplayManager& disp, int y, int activeTab) {
    const char* tabs[] = {"A:Active", "S:History", "D:Stats"};
    int x = 2;
    for (int i = 0; i < 3; i++) {
        bool sel = (i == activeTab);
        disp.setTextSize(1);
        if (sel) {
            disp.setTextColor(TFT_BLACK, TFT_CYAN);
            int w = strlen(tabs[i]) * 6 + 4;
            disp.fillRect(x, y, w, TAB_BAR_H, TFT_CYAN);
        } else {
            disp.setTextColor(TFT_DARKGREY);
        }
        disp.setCursor(x + 2, y + 1);
        disp.print(tabs[i]);
        x += strlen(tabs[i]) * 6 + 8;
    }
    disp.drawLine(0, y + TAB_BAR_H, DISPLAY_WIDTH, y + TAB_BAR_H, TFT_DARKGREY);
}

// Calculate bearing from (lat1,lon1) to (lat2,lon2) in degrees
static double bearing(double lat1, double lon1, double lat2, double lon2) {
    double dLon = (lon2 - lon1) * M_PI / 180.0;
    double y = sin(dLon) * cos(lat2 * M_PI / 180.0);
    double x = cos(lat1 * M_PI / 180.0) * sin(lat2 * M_PI / 180.0) -
               sin(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) * cos(dLon);
    double brng = atan2(y, x) * 180.0 / M_PI;
    return fmod(brng + 360.0, 360.0);
}

// Haversine distance in meters
static double haversine(double lat1, double lon1, double lat2, double lon2) {
    double R = 6371000;
    double dLat = (lat2 - lat1) * M_PI / 180.0;
    double dLon = (lon2 - lon1) * M_PI / 180.0;
    double a = sin(dLat / 2) * sin(dLat / 2) +
               cos(lat1 * M_PI / 180.0) * cos(lat2 * M_PI / 180.0) *
               sin(dLon / 2) * sin(dLon / 2);
    return R * 2 * atan2(sqrt(a), sqrt(1 - a));
}

// Draw a direction arrow
static void drawArrow(DisplayManager& disp, int cx, int cy, int r, double deg, uint16_t color) {
    float rad = deg * M_PI / 180.0;
    int ax = (int)(r * sin(rad));
    int ay = (int)(-r * cos(rad));
    disp.drawLine(cx, cy, cx + ax, cy + ay, color);
    disp.fillCircle(cx + ax, cy + ay, 2, color);
    disp.drawCircle(cx, cy, r + 1, TFT_DARKGREY);
}

// ---- Tab A: Active track ----
static void drawActiveTab(DisplayManager& disp, GpsManager& gps,
                          const Waypoint* waypoints, int wpCount,
                          bool recording, bool backtrackMode) {
    int contentY = disp.contentY();
    int mapY = MAP_AREA_Y(contentY);
    int mapH = MAP_AREA_H(disp.contentHeight());

    static TrackPoint points[TRACK_BUFFER_SIZE];
    int count = 0;
    gps.getTrackPoints(points, count, TRACK_BUFFER_SIZE);

    GpsData gpsData;
    gps.getGpsData(gpsData);

    if (count < 1 && !gpsData.hasFix) {
        if (!recording) {
            disp.drawCenteredText("No active recording", mapY + mapH / 2 - 10, TFT_DARKGREY);
            disp.drawCenteredText("Hold SPACE 2s to start", mapY + mapH / 2 + 4, TFT_YELLOW);
        } else {
            disp.drawCenteredText(tr(STR_NO_FIX), mapY + mapH / 2 - 4, TFT_RED);
        }
        return;
    }

    // Bounding box
    double minLat = 90, maxLat = -90, minLon = 180, maxLon = -180;
    for (int i = 0; i < count; i++) {
        if (points[i].lat < minLat) minLat = points[i].lat;
        if (points[i].lat > maxLat) maxLat = points[i].lat;
        if (points[i].lon < minLon) minLon = points[i].lon;
        if (points[i].lon > maxLon) maxLon = points[i].lon;
    }
    if (gpsData.hasFix) {
        if (gpsData.lat < minLat) minLat = gpsData.lat;
        if (gpsData.lat > maxLat) maxLat = gpsData.lat;
        if (gpsData.lon < minLon) minLon = gpsData.lon;
        if (gpsData.lon > maxLon) maxLon = gpsData.lon;
    }
    double latRange = maxLat - minLat;
    double lonRange = maxLon - minLon;
    if (latRange < 0.001) latRange = 0.001;
    if (lonRange < 0.001) lonRange = 0.001;
    minLat -= latRange * 0.1; maxLat += latRange * 0.1;
    minLon -= lonRange * 0.1; maxLon += lonRange * 0.1;
    latRange = maxLat - minLat;
    lonRange = maxLon - minLon;

    auto toX = [&](double lon) -> int { return (int)((lon - minLon) / lonRange * DISPLAY_WIDTH); };
    auto toY = [&](double lat) -> int { return mapY + mapH - (int)((lat - minLat) / latRange * mapH); };

    // Draw track
    for (int i = 1; i < count; i++) {
        uint16_t c = TFT_BLUE;
        if (i > count * 2 / 3) c = TFT_CYAN;
        if (i > count * 9 / 10) c = TFT_WHITE;
        disp.drawLine(toX(points[i-1].lon), toY(points[i-1].lat),
                      toX(points[i].lon), toY(points[i].lat), c);
    }

    // Waypoints
    for (int i = 0; i < wpCount; i++)
        disp.fillCircle(toX(waypoints[i].lon), toY(waypoints[i].lat), 2, TFT_YELLOW);

    // Current position
    if (gpsData.hasFix) {
        int cx = toX(gpsData.lon), cy = toY(gpsData.lat);
        bool blink = (millis() / 500) % 2 == 0;
        disp.fillCircle(cx, cy, 3, blink ? TFT_RED : TFT_YELLOW);
    }

    // Backtrack mode: show arrow to first track point + distance
    if (backtrackMode && count > 0 && gpsData.hasFix) {
        double targetLat = points[0].lat, targetLon = points[0].lon;
        double dist = haversine(gpsData.lat, gpsData.lon, targetLat, targetLon);
        double brng = bearing(gpsData.lat, gpsData.lon, targetLat, targetLon);

        // Draw arrow in bottom-left
        drawArrow(disp, 20, mapY + mapH - 16, 10, brng, TFT_GREEN);

        // Distance text
        disp.setTextSize(1);
        disp.setTextColor(TFT_GREEN);
        disp.setCursor(35, mapY + mapH - 20);
        if (dist > 1000)
            disp.printf("%.1fkm", dist / 1000);
        else
            disp.printf("%.0fm", dist);

        // Target marker on map
        int tx = toX(targetLon), ty = toY(targetLat);
        disp.fillCircle(tx, ty, 3, TFT_GREEN);

        // Backtrack label
        disp.setTextColor(TFT_GREEN);
        disp.setCursor(DISPLAY_WIDTH - 60, mapY + 2);
        disp.print("BACKTRACK");
    }

    // REC indicator
    if (recording) {
        bool flash = (millis() / 500) % 2 == 0;
        if (flash) disp.fillCircle(DISPLAY_WIDTH - 8, mapY + 5, 3, TFT_RED);
        disp.setTextSize(1);
        disp.setTextColor(TFT_RED);
        disp.setCursor(DISPLAY_WIDTH - 26, mapY + 2);
        disp.print("REC");
    }

    // Info bar
    int infoY = mapY + mapH + 2;
    disp.setTextSize(1);
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, infoY);
    disp.printf("Pts:%d  %.2fkm", count, gpsData.totalDistance);
    if (!backtrackMode) {
        disp.setCursor(170, infoY);
        disp.print("B:backtrack");
    } else {
        disp.setCursor(170, infoY);
        disp.setTextColor(TFT_GREEN);
        disp.print("B:stop");
    }
}

// ---- Tab S: History ----
static void drawHistoryTab(DisplayManager& disp, StorageManager* storage,
                           int& selectedTrack, int& trackCount) {
    int contentY = disp.contentY();
    int y = MAP_AREA_Y(contentY);

    if (!storage || !storage->isSdAvailable()) {
        disp.drawCenteredText("No SD card", y + 30, TFT_RED);
        return;
    }

    // List GPX files
    static StorageManager::TrackFile files[20];
    static uint32_t lastRefresh = 0;
    if (millis() - lastRefresh > 5000 || trackCount == 0) {
        trackCount = storage->listTrackFiles(files, 20);
        lastRefresh = millis();
    }

    if (trackCount == 0) {
        disp.drawCenteredText("No tracks saved yet", y + 20, TFT_DARKGREY);
        disp.drawCenteredText("Hold SPACE 2s to record", y + 34, TFT_YELLOW);
        disp.setTextSize(1);
        disp.setTextColor(TFT_DARKGREY);
        disp.setCursor(4, y + 55);
        disp.print("Tracks: /cardputer-sos/tracks/");
        return;
    }

    // Clamp selection
    if (selectedTrack >= trackCount) selectedTrack = trackCount - 1;
    if (selectedTrack < 0) selectedTrack = 0;

    disp.setTextSize(1);
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(2, y);
    disp.printf("Tracks (%d files):", trackCount);
    y += 11;

    // Show visible window of files
    int maxVisible = 7;
    int startIdx = 0;
    if (selectedTrack >= maxVisible) startIdx = selectedTrack - maxVisible + 1;

    for (int i = startIdx; i < trackCount && i < startIdx + maxVisible; i++) {
        bool sel = (i == selectedTrack);
        if (sel) disp.fillRect(0, y, DISPLAY_WIDTH, 10, TFT_NAVY);

        disp.setTextColor(sel ? TFT_WHITE : TFT_DARKGREY, sel ? TFT_NAVY : TFT_BLACK);
        disp.setCursor(4, y + 1);
        disp.print(files[i].name);

        disp.setCursor(180, y + 1);
        if (files[i].size > 1024)
            disp.printf("%dKB", files[i].size / 1024);
        else
            disp.printf("%dB", files[i].size);

        y += 10;
    }

    // Hint
    int hintY = disp.contentY() + disp.contentHeight() - 8;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, hintY);
    disp.print("[;/.]:scroll");
}

// ---- Tab D: Stats ----
static void drawStatsTab(DisplayManager& disp, GpsManager& gps,
                         const GpsData& gpsData) {
    int contentY = disp.contentY();
    int y = MAP_AREA_Y(contentY);

    static TrackPoint points[TRACK_BUFFER_SIZE];
    int count = 0;
    gps.getTrackPoints(points, count, TRACK_BUFFER_SIZE);

    if (count < 2) {
        disp.drawCenteredText("Need track data", y + 30, TFT_DARKGREY);
        return;
    }

    double totalDist = gpsData.totalDistance;
    double maxSpeed = 0, speedSum = 0;
    double minAlt = 99999, maxAlt = -99999;
    double totalAscent = 0, totalDescent = 0;
    int movingPts = 0;

    for (int i = 0; i < count; i++) {
        if (points[i].speed > maxSpeed) maxSpeed = points[i].speed;
        if (points[i].speed > 0.3) { speedSum += points[i].speed; movingPts++; }
        if (points[i].altitude < minAlt) minAlt = points[i].altitude;
        if (points[i].altitude > maxAlt) maxAlt = points[i].altitude;
        if (i > 0) {
            double dAlt = points[i].altitude - points[i-1].altitude;
            if (dAlt > 1.0) totalAscent += dAlt;
            else if (dAlt < -1.0) totalDescent -= dAlt;
        }
    }
    double avgMovingSpeed = movingPts > 0 ? speedSum / movingPts : 0;
    uint32_t elapsed = (count >= 2) ?
        (points[count-1].timestamp - points[0].timestamp) / 1000 : 0;

    // Pace (min/km) - only if moving
    double paceMinKm = (avgMovingSpeed > 0.1) ? 60.0 / avgMovingSpeed : 0;

    // Current gradient (last 5 points)
    double gradient = 0;
    if (count >= 5) {
        double dAlt = points[count-1].altitude - points[count-5].altitude;
        double dDist = 0;
        for (int i = count-4; i < count; i++) {
            dDist += haversine(points[i-1].lat, points[i-1].lon,
                               points[i].lat, points[i].lon);
        }
        if (dDist > 1.0) gradient = (dAlt / dDist) * 100.0; // percent
    }

    disp.setTextSize(1);

    auto stat = [&](const char* label, const char* val, uint16_t vc) {
        disp.setTextColor(TFT_DARKGREY);
        disp.setCursor(4, y);
        disp.print(label);
        disp.setTextColor(vc);
        disp.setCursor(80, y);
        disp.print(val);
        y += 10;
    };

    char buf[28];

    snprintf(buf, sizeof(buf), "%.2f km", totalDist);
    stat("Distance", buf, TFT_GREEN);

    snprintf(buf, sizeof(buf), "+%.0fm -%.0fm (%.0fm)", totalAscent, totalDescent, maxAlt - minAlt);
    stat("Vert", buf, TFT_CYAN);

    snprintf(buf, sizeof(buf), "%.1f avg / %.1f max km/h", avgMovingSpeed, maxSpeed);
    stat("Speed", buf, TFT_YELLOW);

    if (paceMinKm > 0 && paceMinKm < 999) {
        int pm = (int)paceMinKm;
        int ps = (int)((paceMinKm - pm) * 60);
        snprintf(buf, sizeof(buf), "%d:%02d min/km", pm, ps);
    } else {
        snprintf(buf, sizeof(buf), "--:-- min/km");
    }
    stat("Pace", buf, TFT_ORANGE);

    snprintf(buf, sizeof(buf), "%.0f%% %s", fabs(gradient),
             gradient > 2 ? "uphill" : gradient < -2 ? "downhill" : "flat");
    stat("Slope", buf, gradient > 2 ? TFT_RED : gradient < -2 ? TFT_CYAN : TFT_WHITE);

    int h = elapsed / 3600, m = (elapsed % 3600) / 60;
    snprintf(buf, sizeof(buf), "%dh %02dm  (%d pts)", h, m, count);
    stat("Time", buf, TFT_WHITE);

    // Current position summary at bottom
    int infoY = DISPLAY_HEIGHT - 10;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, infoY);
    disp.printf("Now: %.0fm alt  %.1f km/h  %s",
                gpsData.altitude, gpsData.speed,
                gpsData.hasFix ? "GPS OK" : "No fix");
}

// ---- Main entry point ----
void drawTrackScreen(DisplayManager& disp, GpsManager& gps,
                     const Waypoint* waypoints, int wpCount,
                     bool recording, int activeTab, bool backtrack,
                     StorageManager* storage, int& histSel, int& histCnt) {
    int contentY = disp.contentY();
    drawTabBar(disp, contentY, activeTab);

    GpsData gpsData;
    gps.getGpsData(gpsData);

    switch (activeTab) {
        case 0: drawActiveTab(disp, gps, waypoints, wpCount, recording, backtrack); break;
        case 1: drawHistoryTab(disp, storage, histSel, histCnt); break;
        case 2: drawStatsTab(disp, gps, gpsData); break;
    }
}
