#include "ui_manager.h"
#include "../i18n/strings.h"
#include <cmath>

// Map area
#define MAP_X       0
#define MAP_Y_OFF   2  // offset from contentY
#define MAP_W       DISPLAY_WIDTH
#define MAP_H       (DISPLAY_HEIGHT - STATUS_BAR_HEIGHT - 16)

// Waypoint colors per type
static uint16_t waypointColor(WaypointType t) {
    switch (t) {
        case WP_WATER:     return TFT_CYAN;
        case WP_RIVER:     return TFT_BLUE;
        case WP_GATE:      return TFT_YELLOW;
        case WP_CAMP:      return TFT_GREEN;
        case WP_PARKING:   return TFT_BLUE;
        case WP_JUNCTION:  return TFT_YELLOW;
        case WP_DANGER:    return TFT_RED;
        case WP_SHELTER:   return TFT_RED;
        case WP_VIEWPOINT: return TFT_CYAN;
        case WP_RUINS:     return TFT_DARKGREY;
        case WP_BRIDGE:    return TFT_ORANGE;
        case WP_FOOD:      return TFT_RED;
        default:           return TFT_WHITE;
    }
}

// Waypoint 5x5 mini-icons for map display
static void drawWaypointMini(DisplayManager& disp, int cx, int cy, WaypointType t) {
    uint16_t c = waypointColor(t);
    // Draw a small filled diamond/marker
    disp.drawPixel(cx, cy - 2, c);
    disp.drawLine(cx - 1, cy - 1, cx + 1, cy - 1, c);
    disp.drawLine(cx - 2, cy, cx + 2, cy, c);
    disp.drawLine(cx - 1, cy + 1, cx + 1, cy + 1, c);
    disp.drawPixel(cx, cy + 2, c);
    // White center dot for visibility
    disp.drawPixel(cx, cy, TFT_WHITE);
}

void drawMap(DisplayManager& disp, GpsManager& gps,
             const Waypoint* waypoints, int wpCount) {
    int mapY = disp.contentY() + MAP_Y_OFF;

    // Get track points
    TrackPoint points[TRACK_BUFFER_SIZE];
    int count = 0;
    gps.getTrackPoints(points, count, TRACK_BUFFER_SIZE);

    GpsData gpsData;
    gps.getGpsData(gpsData);

    if (count < 1 && !gpsData.hasFix) {
        disp.drawCenteredText(tr(STR_NO_FIX), mapY + MAP_H / 2 - 4, TFT_RED);
        return;
    }

    // Calculate bounding box
    double minLat = 90, maxLat = -90, minLon = 180, maxLon = -180;

    for (int i = 0; i < count; i++) {
        if (points[i].lat < minLat) minLat = points[i].lat;
        if (points[i].lat > maxLat) maxLat = points[i].lat;
        if (points[i].lon < minLon) minLon = points[i].lon;
        if (points[i].lon > maxLon) maxLon = points[i].lon;
    }

    // Include current position
    if (gpsData.hasFix) {
        if (gpsData.lat < minLat) minLat = gpsData.lat;
        if (gpsData.lat > maxLat) maxLat = gpsData.lat;
        if (gpsData.lon < minLon) minLon = gpsData.lon;
        if (gpsData.lon > maxLon) maxLon = gpsData.lon;
    }

    // Include waypoints in bounding box
    for (int i = 0; i < wpCount; i++) {
        if (waypoints[i].lat < minLat) minLat = waypoints[i].lat;
        if (waypoints[i].lat > maxLat) maxLat = waypoints[i].lat;
        if (waypoints[i].lon < minLon) minLon = waypoints[i].lon;
        if (waypoints[i].lon > maxLon) maxLon = waypoints[i].lon;
    }

    // Add padding (10%)
    double latRange = maxLat - minLat;
    double lonRange = maxLon - minLon;

    // Minimum range (about 100m)
    if (latRange < 0.001) latRange = 0.001;
    if (lonRange < 0.001) lonRange = 0.001;

    double padding = 0.1;
    minLat -= latRange * padding;
    maxLat += latRange * padding;
    minLon -= lonRange * padding;
    maxLon += lonRange * padding;

    latRange = maxLat - minLat;
    lonRange = maxLon - minLon;

    // Map coordinates to pixels
    auto mapXfn = [&](double lon) -> int {
        return MAP_X + (int)((lon - minLon) / lonRange * MAP_W);
    };
    auto mapYfn = [&](double lat) -> int {
        // Invert Y: higher lat = higher on screen
        return mapY + MAP_H - (int)((lat - minLat) / latRange * MAP_H);
    };

    // Draw border
    disp.drawRect(MAP_X, mapY, MAP_W, MAP_H, TFT_DARKGREY);

    // Draw grid (4x4)
    for (int i = 1; i < 4; i++) {
        int gx = MAP_X + i * MAP_W / 4;
        int gy = mapY + i * MAP_H / 4;
        for (int j = mapY; j < mapY + MAP_H; j += 3)
            disp.drawPixel(gx, j, TFT_DARKGREY);
        for (int j = MAP_X; j < MAP_X + MAP_W; j += 3)
            disp.drawPixel(j, gy, TFT_DARKGREY);
    }

    // Draw track points as connected line
    for (int i = 1; i < count; i++) {
        int x0 = mapXfn(points[i - 1].lon);
        int y0 = mapYfn(points[i - 1].lat);
        int x1 = mapXfn(points[i].lon);
        int y1 = mapYfn(points[i].lat);

        // Color gradient: older points dimmer
        uint16_t color = TFT_BLUE;
        if (i > count * 2 / 3) color = TFT_CYAN;
        if (i > count * 9 / 10) color = TFT_WHITE;

        disp.drawLine(x0, y0, x1, y1, color);
    }

    // Draw breadcrumb dots
    for (int i = 0; i < count; i++) {
        int px = mapXfn(points[i].lon);
        int py = mapYfn(points[i].lat);
        disp.drawPixel(px, py, TFT_GREEN);
    }

    // Draw waypoint markers
    for (int i = 0; i < wpCount; i++) {
        int wx = mapXfn(waypoints[i].lon);
        int wy = mapYfn(waypoints[i].lat);
        drawWaypointMini(disp, wx, wy, waypoints[i].type);
    }

    // Draw current position (blinking crosshair)
    if (gpsData.hasFix) {
        int cx = mapXfn(gpsData.lon);
        int cy = mapYfn(gpsData.lat);
        bool blink = (millis() / 500) % 2 == 0;
        uint16_t posColor = blink ? TFT_RED : TFT_YELLOW;

        disp.fillCircle(cx, cy, 3, posColor);
        disp.drawLine(cx - 6, cy, cx + 6, cy, posColor);
        disp.drawLine(cx, cy - 6, cx, cy + 6, posColor);
    }

    // North indicator (top-left)
    disp.setTextColor(TFT_RED);
    disp.setCursor(MAP_X + 3, mapY + 2);
    disp.setTextSize(1);
    disp.print(tr(STR_NORTH));

    // Scale indicator (bottom)
    int infoY = mapY + MAP_H + 2;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, infoY);
    disp.setTextSize(1);

    // Approximate scale in meters
    double metersPerDegLat = 111320.0;
    double scaleLat = latRange * metersPerDegLat;
    if (scaleLat > 1000) {
        disp.printf("%s: ~%.1f km", tr(STR_SCALE), scaleLat / 1000.0);
    } else {
        disp.printf("%s: ~%.0f m", tr(STR_SCALE), scaleLat);
    }

    // Point count + waypoint count
    disp.setCursor(150, infoY);
    disp.printf("Pts:%d Mk:%d", count, wpCount);
}
