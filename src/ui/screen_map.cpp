#include "ui_manager.h"
#include "../i18n/strings.h"
#include "../map_data.h"
#include "../storage/storage_manager.h"
#include <SD.h>
#include <cmath>

// Map area
#define MAP_X       0
#define MAP_Y_OFF   2  // offset from contentY
#define MAP_W       DISPLAY_WIDTH
#define MAP_H       (DISPLAY_HEIGHT - STATUS_BAR_HEIGHT - 16)

// Zoom level definitions: lonRange, latRange (levels 0-15)
// 0=world, 5=country, 10=city, 15=neighborhood (~1.4km view)
static const float zoomLonRange[] = {
    360.0f, 180.0f, 90.0f, 45.0f, 22.5f, 11.25f,    // 0-5
    5.625f, 2.8125f, 1.40625f, 0.703125f, 0.3515625f, // 6-10
    0.17578125f, 0.087890625f, 0.0439453125f, 0.02197265625f, 0.010986328125f // 11-15
};
static const float zoomLatRange[] = {
    180.0f, 90.0f, 45.0f, 22.5f, 11.25f, 5.625f,
    2.8125f, 1.40625f, 0.703125f, 0.3515625f, 0.17578125f,
    0.087890625f, 0.0439453125f, 0.02197265625f, 0.010986328125f, 0.005493164063f
};
#define MAX_ZOOM 15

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
    disp.drawPixel(cx, cy - 2, c);
    disp.drawLine(cx - 1, cy - 1, cx + 1, cy - 1, c);
    disp.drawLine(cx - 2, cy, cx + 2, cy, c);
    disp.drawLine(cx - 1, cy + 1, cx + 1, cy + 1, c);
    disp.drawPixel(cx, cy + 2, c);
    disp.drawPixel(cx, cy, TFT_WHITE);
}

// Render a PROGMEM polyline array (Natural Earth format from reference firmware)
// Format: 0x7FFE=bbox header (minLat,maxLat,minLon,maxLon), lat/lon pairs, 0x7FFF=break/end
static void renderPolyArray(DisplayManager& disp, const int16_t* data,
                            float viewMinLon, float viewMinLat,
                            float viewMaxLon, float viewMaxLat,
                            int mapX, int mapY, int mapW, int mapH,
                            uint16_t color) {
    float lonScale = (float)mapW / (viewMaxLon - viewMinLon);
    float latScale = (float)mapH / (viewMaxLat - viewMinLat);
    // Convert view bounds to int16 scale for fast bbox comparison
    int16_t vMinLat = (int16_t)(viewMinLat * 100);
    int16_t vMaxLat = (int16_t)(viewMaxLat * 100);
    int16_t vMinLon = (int16_t)(viewMinLon * 100);
    int16_t vMaxLon = (int16_t)(viewMaxLon * 100);

    int idx = 0;
    bool skipSegment = false;
    int prevX = -1, prevY = -1;

    for (;;) {
        int16_t val = (int16_t)pgm_read_word(&data[idx++]);

        if (val == 0x7FFF) {
            // Segment break or end — check next value
            int16_t next = (int16_t)pgm_read_word(&data[idx]);
            if (next == 0x7FFF) break; // Double 0x7FFF = end of array
            prevX = prevY = -1;
            skipSegment = false;
            continue;
        }

        if (val == 0x7FFE) {
            // Bbox header: minLat, maxLat, minLon, maxLon
            int16_t bMinLat = (int16_t)pgm_read_word(&data[idx++]);
            int16_t bMaxLat = (int16_t)pgm_read_word(&data[idx++]);
            int16_t bMinLon = (int16_t)pgm_read_word(&data[idx++]);
            int16_t bMaxLon = (int16_t)pgm_read_word(&data[idx++]);
            // Fast viewport culling
            skipSegment = (bMaxLon < vMinLon || bMinLon > vMaxLon ||
                           bMaxLat < vMinLat || bMinLat > vMaxLat);
            prevX = prevY = -1;
            continue;
        }

        // val is a lat coordinate, next is lon
        int16_t lat100 = val;
        int16_t lon100 = (int16_t)pgm_read_word(&data[idx++]);

        if (skipSegment) continue;

        float lat = lat100 / 100.0f;
        float lon = lon100 / 100.0f;

        int sx = mapX + (int)((lon - viewMinLon) * lonScale);
        int sy = mapY + mapH - (int)((lat - viewMinLat) * latScale);

        if (prevX >= 0) {
            // Only draw if both endpoints are within the map area
            // (prevents drawing over status bar and info bar)
            bool aIn = (sx >= mapX && sx < mapX + mapW && sy >= mapY && sy < mapY + mapH);
            bool bIn = (prevX >= mapX && prevX < mapX + mapW && prevY >= mapY && prevY < mapY + mapH);
            if (aIn && bIn) {
                disp.drawLine(prevX, prevY, sx, sy, color);
            }
        }
        prevX = sx;
        prevY = sy;
    }
}

// Stream-render a map layer from SD card binary file
// Same format as PROGMEM: 0x7FFE bbox markers, 0x7FFF breaks, int16_t lat/lon pairs
static void renderSdLayer(DisplayManager& disp, const char* path,
                          float viewMinLon, float viewMinLat,
                          float viewMaxLon, float viewMaxLat,
                          int mapX, int mapY, int mapW, int mapH,
                          uint16_t color) {
    File f = SD.open(path, FILE_READ);
    if (!f) {
        Serial.printf("[MAP] SD layer not found: %s\n", path);
        return;
    }
    Serial.printf("[MAP] Rendering SD layer: %s (%u bytes)\n", path, f.size());

    float lonScale = (float)mapW / (viewMaxLon - viewMinLon);
    float latScale = (float)mapH / (viewMaxLat - viewMinLat);
    int16_t vMinLat = (int16_t)(viewMinLat * 100);
    int16_t vMaxLat = (int16_t)(viewMaxLat * 100);
    int16_t vMinLon = (int16_t)(viewMinLon * 100);
    int16_t vMaxLon = (int16_t)(viewMaxLon * 100);

    // Read buffer — process in chunks for speed
    const int BUF_INTS = 512;
    int16_t buf[BUF_INTS];
    int bufPos = BUF_INTS; // force initial read
    int bufLen = 0;
    bool eof = false;

    auto readNext = [&]() -> int16_t {
        if (bufPos >= bufLen) {
            if (eof) return 0x7FFF;
            size_t bytesRead = f.read((uint8_t*)buf, BUF_INTS * 2);
            bufLen = bytesRead / 2;
            bufPos = 0;
            if (bufLen == 0) { eof = true; return 0x7FFF; }
        }
        return buf[bufPos++];
    };

    bool skipSegment = false;
    int prevX = -1, prevY = -1;

    for (;;) {
        int16_t val = readNext();
        if (eof && val == 0x7FFF) break;

        if (val == 0x7FFF) {
            int16_t next = readNext();
            if (next == 0x7FFF) break;
            // Put next back
            bufPos--;
            prevX = prevY = -1;
            skipSegment = false;
            continue;
        }

        if (val == 0x7FFE) {
            int16_t bMinLat = readNext();
            int16_t bMaxLat = readNext();
            int16_t bMinLon = readNext();
            int16_t bMaxLon = readNext();
            skipSegment = (bMaxLon < vMinLon || bMinLon > vMaxLon ||
                           bMaxLat < vMinLat || bMinLat > vMaxLat);
            prevX = prevY = -1;
            continue;
        }

        int16_t lat100 = val;
        int16_t lon100 = readNext();

        if (skipSegment) continue;

        float lat = lat100 / 100.0f;
        float lon = lon100 / 100.0f;

        int sx = mapX + (int)((lon - viewMinLon) * lonScale);
        int sy = mapY + mapH - (int)((lat - viewMinLat) * latScale);

        if (prevX >= 0) {
            bool aIn = (sx >= mapX && sx < mapX + mapW && sy >= mapY && sy < mapY + mapH);
            bool bIn = (prevX >= mapX && prevX < mapX + mapW && prevY >= mapY && prevY < mapY + mapH);
            if (aIn && bIn) {
                disp.drawLine(prevX, prevY, sx, sy, color);
            }
        }
        prevX = sx;
        prevY = sy;
    }

    f.close();
}

// Draw adaptive grid lines
static void drawGrid(DisplayManager& disp, float viewMinLon, float viewMinLat,
                     float viewMaxLon, float viewMaxLat,
                     int mapX, int mapY, int mapW, int mapH) {
    float lonRange = viewMaxLon - viewMinLon;
    float latRange = viewMaxLat - viewMinLat;

    // Adaptive grid spacing
    float gridSpacing;
    if (lonRange > 180) gridSpacing = 30.0f;
    else if (lonRange > 90) gridSpacing = 15.0f;
    else if (lonRange > 45) gridSpacing = 10.0f;
    else if (lonRange > 20) gridSpacing = 5.0f;
    else if (lonRange > 10) gridSpacing = 2.0f;
    else if (lonRange > 5) gridSpacing = 1.0f;
    else gridSpacing = 0.5f;

    float lonScale = (float)mapW / (viewMaxLon - viewMinLon);
    float latScale = (float)mapH / (viewMaxLat - viewMinLat);

    // Vertical grid lines (longitude)
    float startLon = floorf(viewMinLon / gridSpacing) * gridSpacing;
    for (float lon = startLon; lon <= viewMaxLon; lon += gridSpacing) {
        if (lon < viewMinLon) continue;
        int sx = mapX + (int)((lon - viewMinLon) * lonScale);
        if (sx >= mapX && sx <= mapX + mapW) {
            for (int y = mapY; y < mapY + mapH; y += 3)
                disp.drawPixel(sx, y, TFT_DARKGREY);
        }
    }

    // Horizontal grid lines (latitude)
    float startLat = floorf(viewMinLat / gridSpacing) * gridSpacing;
    for (float lat = startLat; lat <= viewMaxLat; lat += gridSpacing) {
        if (lat < viewMinLat) continue;
        int sy = mapY + mapH - (int)((lat - viewMinLat) * latScale);
        if (sy >= mapY && sy <= mapY + mapH) {
            for (int x = mapX; x < mapX + mapW; x += 3)
                disp.drawPixel(x, sy, TFT_DARKGREY);
        }
    }
}

// Collision-based city decluttering
// Tracks screen positions of drawn cities to avoid overlap
#define MAX_DRAWN_CITIES 120
static int16_t drawnX[MAX_DRAWN_CITIES];
static int16_t drawnY[MAX_DRAWN_CITIES];
static int drawnCount = 0;

static bool cityTooClose(int sx, int sy, int minDist) {
    int minDist2 = minDist * minDist;
    for (int i = 0; i < drawnCount; i++) {
        int dx = sx - drawnX[i];
        int dy = sy - drawnY[i];
        if (dx * dx + dy * dy < minDist2) return true;
    }
    return false;
}

static void drawCityAt(DisplayManager& disp, int sx, int sy,
                       const char* name, uint16_t dotColor,
                       int mapX, int mapY, int mapW, int mapH,
                       bool showName, bool bigDot) {
    if (sx < mapX || sx >= mapX + mapW || sy < mapY || sy >= mapY + mapH) return;

    disp.fillCircle(sx, sy, bigDot ? 2 : 1, dotColor);

    if (showName && drawnCount < MAX_DRAWN_CITIES) {
        disp.setTextSize(1);
        disp.setTextColor(TFT_WHITE);
        int nameX = sx + 4;
        int nameLen = strlen(name) * 6;
        if (nameX + nameLen > mapX + mapW) nameX = sx - nameLen - 3;
        if (nameX >= mapX && sy >= mapY + 4 && sy < mapY + mapH - 4) {
            disp.setCursor(nameX, sy - 4);
            disp.print(name);
        }
    }

    if (drawnCount < MAX_DRAWN_CITIES) {
        drawnX[drawnCount] = sx;
        drawnY[drawnCount] = sy;
        drawnCount++;
    }
}

// Try to draw a city; returns true if drawn (not culled by collision)
static bool tryDrawCity(DisplayManager& disp, const MapCity& city,
                        float viewMinLon, float viewMinLat,
                        float lonScale, float latScale,
                        int mapX, int mapY, int mapW, int mapH,
                        int minDist, uint16_t color, bool showName, bool bigDot) {
    float lat = city.lat10 / 100.0f;
    float lon = city.lon10 / 100.0f;

    int sx = mapX + (int)((lon - viewMinLon) * lonScale);
    int sy = mapY + mapH - (int)((lat - viewMinLat) * latScale);

    if (sx < mapX - 5 || sx >= mapX + mapW + 5 ||
        sy < mapY - 5 || sy >= mapY + mapH + 5) return false;

    if (cityTooClose(sx, sy, minDist)) return false;

    drawCityAt(disp, sx, sy, city.name, color, mapX, mapY, mapW, mapH, showName, bigDot);
    return true;
}

// Draw cities with collision-based decluttering
// Cities are processed in population order; smaller cities near larger ones are skipped
static void drawCities(DisplayManager& disp, float viewMinLon, float viewMinLat,
                       float viewMaxLon, float viewMaxLat,
                       int mapX, int mapY, int mapW, int mapH, int zoom,
                       const MapCity* sdCities, int sdCityCount) {
    drawnCount = 0;

    float lonScale = (float)mapW / (viewMaxLon - viewMinLon);
    float latScale = (float)mapH / (viewMaxLat - viewMinLat);

    // Minimum pixel distance between cities (prevents clumping)
    int minDist = (zoom <= 2) ? 35 : (zoom <= 4) ? 25 : (zoom <= 6) ? 18 : (zoom <= 8) ? 12 : 8;
    bool showNames = (zoom >= 4);

    // How many firmware cities to consider — at high zoom scan ALL to find nearby ones
    int maxFw = (zoom <= 1) ? 50 : (zoom <= 3) ? 300 : (int)NUM_CITIES;
    if (maxFw > (int)NUM_CITIES) maxFw = NUM_CITIES;

    // 1. Draw firmware cities (>50K pop) — biggest first
    for (int i = 0; i < maxFw && drawnCount < MAX_DRAWN_CITIES; i++) {
        MapCity city;
        memcpy_P(&city, &cityList[i], sizeof(MapCity));

        float lat = city.lat10 / 100.0f;
        float lon = city.lon10 / 100.0f;
        if (lon < viewMinLon || lon > viewMaxLon ||
            lat < viewMinLat || lat > viewMaxLat) continue;

        uint16_t color = (i < 30) ? TFT_YELLOW : TFT_WHITE;
        bool big = (i < 30); // Top 30 cities get bigger dots
        tryDrawCity(disp, city, viewMinLon, viewMinLat, lonScale, latScale,
                    mapX, mapY, mapW, mapH, minDist, color, showNames, big);
    }

    // 2. Draw SD-loaded nearby cities (smaller towns)
    if (sdCities && sdCityCount > 0 && zoom >= 5) {
        for (int i = 0; i < sdCityCount && drawnCount < MAX_DRAWN_CITIES; i++) {
            float lat = sdCities[i].lat10 / 100.0f;
            float lon = sdCities[i].lon10 / 100.0f;
            if (lon < viewMinLon || lon > viewMaxLon ||
                lat < viewMinLat || lat > viewMaxLat) continue;

            tryDrawCity(disp, sdCities[i], viewMinLon, viewMinLat, lonScale, latScale,
                        mapX, mapY, mapW, mapH, minDist, 0x7BEF, showNames, false);
        }
    }
}

// ==========================================================================
// Original GPS trail map (screen 2)
// ==========================================================================
void drawMap(DisplayManager& disp, GpsManager& gps,
             const Waypoint* waypoints, int wpCount) {
    int mapY = disp.contentY() + MAP_Y_OFF;

    static TrackPoint points[TRACK_BUFFER_SIZE]; // static to avoid 6KB stack alloc
    int count = 0;
    gps.getTrackPoints(points, count, TRACK_BUFFER_SIZE);

    GpsData gpsData;
    gps.getGpsData(gpsData);

    if (count < 1 && !gpsData.hasFix) {
        disp.drawCenteredText(tr(STR_NO_FIX), mapY + MAP_H / 2 - 4, TFT_RED);
        return;
    }

    // Calculate bounding box from track + current position + waypoints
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
    for (int i = 0; i < wpCount; i++) {
        if (waypoints[i].lat < minLat) minLat = waypoints[i].lat;
        if (waypoints[i].lat > maxLat) maxLat = waypoints[i].lat;
        if (waypoints[i].lon < minLon) minLon = waypoints[i].lon;
        if (waypoints[i].lon > maxLon) maxLon = waypoints[i].lon;
    }

    double latRange = maxLat - minLat;
    double lonRange = maxLon - minLon;
    if (latRange < 0.001) latRange = 0.001;
    if (lonRange < 0.001) lonRange = 0.001;
    double padding = 0.1;
    minLat -= latRange * padding; maxLat += latRange * padding;
    minLon -= lonRange * padding; maxLon += lonRange * padding;
    latRange = maxLat - minLat;
    lonRange = maxLon - minLon;

    auto mapXfn = [&](double lon) -> int {
        return MAP_X + (int)((lon - minLon) / lonRange * MAP_W);
    };
    auto mapYfn = [&](double lat) -> int {
        return mapY + MAP_H - (int)((lat - minLat) / latRange * MAP_H);
    };

    disp.drawRect(MAP_X, mapY, MAP_W, MAP_H, TFT_DARKGREY);

    // Grid
    for (int i = 1; i < 4; i++) {
        int gx = MAP_X + i * MAP_W / 4;
        int gy = mapY + i * MAP_H / 4;
        for (int j = mapY; j < mapY + MAP_H; j += 3) disp.drawPixel(gx, j, TFT_DARKGREY);
        for (int j = MAP_X; j < MAP_X + MAP_W; j += 3) disp.drawPixel(j, gy, TFT_DARKGREY);
    }

    // Track lines
    for (int i = 1; i < count; i++) {
        int x0 = mapXfn(points[i-1].lon), y0 = mapYfn(points[i-1].lat);
        int x1 = mapXfn(points[i].lon), y1 = mapYfn(points[i].lat);
        uint16_t color = TFT_BLUE;
        if (i > count * 2 / 3) color = TFT_CYAN;
        if (i > count * 9 / 10) color = TFT_WHITE;
        disp.drawLine(x0, y0, x1, y1, color);
    }
    for (int i = 0; i < count; i++)
        disp.drawPixel(mapXfn(points[i].lon), mapYfn(points[i].lat), TFT_GREEN);

    // Waypoints
    for (int i = 0; i < wpCount; i++)
        drawWaypointMini(disp, mapXfn(waypoints[i].lon), mapYfn(waypoints[i].lat), waypoints[i].type);

    // Current position
    if (gpsData.hasFix) {
        int cx = mapXfn(gpsData.lon), cy = mapYfn(gpsData.lat);
        bool blink = (millis() / 500) % 2 == 0;
        uint16_t posColor = blink ? TFT_RED : TFT_YELLOW;
        disp.fillCircle(cx, cy, 3, posColor);
        disp.drawLine(cx - 6, cy, cx + 6, cy, posColor);
        disp.drawLine(cx, cy - 6, cx, cy + 6, posColor);
    }

    disp.setTextColor(TFT_RED);
    disp.setCursor(MAP_X + 3, mapY + 2);
    disp.setTextSize(1);
    disp.print(tr(STR_NORTH));

    int infoY = mapY + MAP_H + 2;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, infoY);
    disp.setTextSize(1);
    double metersPerDegLat = 111320.0;
    double scaleLat = latRange * metersPerDegLat;
    if (scaleLat > 1000)
        disp.printf("%s: ~%.1f km", tr(STR_SCALE), scaleLat / 1000.0);
    else
        disp.printf("%s: ~%.0f m", tr(STR_SCALE), scaleLat);
    disp.setCursor(150, infoY);
    disp.printf("Pts:%d Mk:%d", count, wpCount);
}

// ==========================================================================
// Vector world map with zoom (screen 7)
// ==========================================================================
// Static cache sprite for SD map layers (avoids re-reading SD every frame)
static M5Canvas* sdCache = nullptr;
static bool sdCacheValid = false;

void drawWorldMap(DisplayManager& disp, GpsManager& gps,
                  const Waypoint* waypoints, int wpCount, int zoomLevel,
                  const MapCity* sdCities, int sdCityCount,
                  const MapLayers* layers, StorageManager* storage,
                  bool sdDirty) {
    int mapY = disp.contentY() + MAP_Y_OFF;

    // Get GPS data for center point
    GpsData gpsData;
    gps.getGpsData(gpsData);

    // Get track points
    static TrackPoint points[TRACK_BUFFER_SIZE]; // static to avoid 6KB stack alloc
    int count = 0;
    gps.getTrackPoints(points, count, TRACK_BUFFER_SIZE);

    // Clamp zoom level
    if (zoomLevel < 0) zoomLevel = 0;
    if (zoomLevel > MAX_ZOOM) zoomLevel = MAX_ZOOM;

    // Calculate viewport
    float lonRange = zoomLonRange[zoomLevel];
    float latRange = zoomLatRange[zoomLevel];

    float centerLon, centerLat;

    if (zoomLevel == 0) {
        // Whole world view
        centerLon = 0.0f;
        centerLat = 0.0f;
    } else if (gpsData.hasFix) {
        centerLon = (float)gpsData.lon;
        centerLat = (float)gpsData.lat;
    } else if (count > 0) {
        // Center on last known track point
        centerLon = (float)points[count - 1].lon;
        centerLat = (float)points[count - 1].lat;
    } else {
        // Default: center of Europe
        centerLon = 12.0f;
        centerLat = 42.0f;
    }

    float viewMinLon = centerLon - lonRange / 2.0f;
    float viewMaxLon = centerLon + lonRange / 2.0f;
    float viewMinLat = centerLat - latRange / 2.0f;
    float viewMaxLat = centerLat + latRange / 2.0f;

    // Clamp to world bounds
    if (viewMinLat < -90.0f) { viewMinLat = -90.0f; viewMaxLat = viewMinLat + latRange; }
    if (viewMaxLat > 90.0f)  { viewMaxLat = 90.0f;  viewMinLat = viewMaxLat - latRange; }
    if (viewMinLon < -180.0f) { viewMinLon = -180.0f; viewMaxLon = viewMinLon + lonRange; }
    if (viewMaxLon > 180.0f)  { viewMaxLon = 180.0f;  viewMinLon = viewMaxLon - lonRange; }

    // Draw map border
    disp.drawRect(MAP_X, mapY, MAP_W, MAP_H, TFT_DARKGREY);

    // Draw grid
    drawGrid(disp, viewMinLon, viewMinLat, viewMaxLon, viewMaxLat,
             MAP_X, mapY, MAP_W, MAP_H);

    // Render vector map layers (back to front)
    bool hasSd = (storage && storage->isSdAvailable());
    bool useLayers = (layers != nullptr);
    static bool loggedOnce = false;
    if (!loggedOnce) {
        Serial.printf("[MAP] WorldMap render: hasSd=%d useLayers=%d zoom=%d dirty=%d\n",
                      hasSd, useLayers, zoomLevel, sdDirty);
        loggedOnce = true;
    }

    // PROGMEM layers — always fast
    if (!useLayers || layers->rivers) {
        renderPolyArray(disp, riverData, viewMinLon, viewMinLat, viewMaxLon, viewMaxLat,
                        MAP_X, mapY, MAP_W, MAP_H, 0x2B5F); // blue
    }
    if (!useLayers || layers->borders) {
        renderPolyArray(disp, borderData, viewMinLon, viewMinLat, viewMaxLon, viewMaxLat,
                        MAP_X, mapY, MAP_W, MAP_H, 0x7BCF); // light grey
    }

    // SD-based optional layers — cached in sprite to avoid re-reading every frame
    if (hasSd) {
        if (!sdCache) {
            sdCache = new M5Canvas(&M5Cardputer.Display);
            sdCache->createSprite(MAP_W, MAP_H);
            sdCache->setSwapBytes(true);
        }

        if (sdDirty || !sdCacheValid) {
            sdCache->fillSprite(0); // clear (black = transparent)

            // Render SD layers into cache sprite using renderSdLayer
            // We temporarily redirect rendering to the cache
            DisplayManager sdDisp; // temp display wrapper
            // Actually, renderSdLayer takes DisplayManager& but draws via drawLine
            // Let's render directly to sdCache instead
            auto sdRender = [&](const char* path, uint16_t color) {
                File f = SD.open(path, FILE_READ);
                if (!f) return;
                float ls = (float)MAP_W / (viewMaxLon - viewMinLon);
                float las = (float)MAP_H / (viewMaxLat - viewMinLat);
                int16_t vMnLa=(int16_t)(viewMinLat*100),vMxLa=(int16_t)(viewMaxLat*100);
                int16_t vMnLo=(int16_t)(viewMinLon*100),vMxLo=(int16_t)(viewMaxLon*100);
                const int BN=512; int16_t buf[BN]; int bp=BN,bl=0; bool eo=false;
                auto rd=[&]()->int16_t{if(bp>=bl){if(eo)return 0x7FFF;size_t r=f.read((uint8_t*)buf,BN*2);bl=r/2;bp=0;if(!bl){eo=true;return 0x7FFF;}}return buf[bp++];};
                bool skip=false; int px=-1,py=-1;
                for(;;){
                    int16_t v=rd();if(eo&&v==0x7FFF)break;
                    if(v==0x7FFF){int16_t n=rd();if(n==0x7FFF)break;bp--;px=py=-1;skip=false;continue;}
                    if(v==0x7FFE){int16_t a=rd(),b=rd(),c=rd(),d=rd();skip=(d<vMnLo||c>vMxLo||b<vMnLa||a>vMxLa);px=py=-1;continue;}
                    int16_t la=v,lo=rd();if(skip)continue;
                    int sx=(int)((lo/100.0f-viewMinLon)*ls);
                    int sy=MAP_H-(int)((la/100.0f-viewMinLat)*las);
                    if(px>=0&&sx>=0&&sx<MAP_W&&sy>=0&&sy<MAP_H&&px>=0&&px<MAP_W&&py>=0&&py<MAP_H)
                        sdCache->drawLine(px,py,sx,sy,color);
                    px=sx;py=sy;
                }
                f.close();
            };

            if (!useLayers || layers->lakes)
                sdRender("/cardputer-sos/maps/lakes.bin", 0x1A3A);
            if ((!useLayers || layers->urban) && zoomLevel >= 5)
                sdRender("/cardputer-sos/maps/urban.bin", 0x4208);
            if ((!useLayers || layers->states) && zoomLevel >= 3)
                sdRender("/cardputer-sos/maps/states.bin", 0x3186);
            if ((!useLayers || layers->contours) && zoomLevel >= 7) {
                sdRender("/cardputer-sos/maps/contours_alps.bin", 0x4A29);
                sdRender("/cardputer-sos/maps/contours_fansipan.bin", 0x4A29);
            }
            sdCacheValid = true;
            Serial.println("[MAP] SD layers cached");
        }

        // Blit cached sprite onto display (fast — memory copy, black=transparent)
        sdCache->pushSprite(&disp.canvas(), MAP_X, mapY, 0);
    }

    // Coastlines (always from PROGMEM — fast and essential)
    renderPolyArray(disp, coastData, viewMinLon, viewMinLat, viewMaxLon, viewMaxLat,
                    MAP_X, mapY, MAP_W, MAP_H, TFT_GREEN);

    // Cities (firmware + SD-loaded)
    if (!useLayers || layers->cities) {
        drawCities(disp, viewMinLon, viewMinLat, viewMaxLon, viewMaxLat,
                   MAP_X, mapY, MAP_W, MAP_H, zoomLevel,
                   sdCities, sdCityCount);
    }

    // --- Overlay: track breadcrumbs ---
    float lonScale = (float)MAP_W / (viewMaxLon - viewMinLon);
    float latScale = (float)MAP_H / (viewMaxLat - viewMinLat);

    auto mapXfn = [&](double lon) -> int {
        return MAP_X + (int)(((float)lon - viewMinLon) * lonScale);
    };
    auto mapYfn = [&](double lat) -> int {
        return mapY + MAP_H - (int)(((float)lat - viewMinLat) * latScale);
    };

    // Draw track lines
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
        if (px >= MAP_X && px < MAP_X + MAP_W && py >= mapY && py < mapY + MAP_H)
            disp.drawPixel(px, py, TFT_GREEN);
    }

    // Draw waypoint markers
    for (int i = 0; i < wpCount; i++) {
        int wx = mapXfn(waypoints[i].lon);
        int wy = mapYfn(waypoints[i].lat);
        if (wx >= MAP_X - 3 && wx < MAP_X + MAP_W + 3 &&
            wy >= mapY - 3 && wy < mapY + MAP_H + 3) {
            drawWaypointMini(disp, wx, wy, waypoints[i].type);
        }
    }

    // Draw current position (blinking crosshair)
    if (gpsData.hasFix) {
        int cx = mapXfn(gpsData.lon);
        int cy = mapYfn(gpsData.lat);
        if (cx >= MAP_X && cx < MAP_X + MAP_W && cy >= mapY && cy < mapY + MAP_H) {
            bool blink = (millis() / 500) % 2 == 0;
            uint16_t posColor = blink ? TFT_RED : TFT_YELLOW;
            disp.fillCircle(cx, cy, 3, posColor);
            disp.drawLine(cx - 6, cy, cx + 6, cy, posColor);
            disp.drawLine(cx, cy - 6, cx, cy + 6, posColor);
        }
    }

    // North indicator
    disp.setTextColor(TFT_RED);
    disp.setCursor(MAP_X + 3, mapY + 2);
    disp.setTextSize(1);
    disp.print(tr(STR_NORTH));

    // Heading arrow (top-right corner, small compass)
    if (gpsData.hasFix && gpsData.speed > 0.5) {
        int hx = MAP_X + MAP_W - 12, hy = mapY + 12;
        float rad = gpsData.course * 3.14159f / 180.0f;
        int ax = (int)(8 * sinf(rad)), ay = (int)(-8 * cosf(rad));
        disp.drawLine(hx, hy, hx + ax, hy + ay, TFT_CYAN);
        disp.fillCircle(hx + ax, hy + ay, 1, TFT_YELLOW);
        disp.drawCircle(hx, hy, 9, TFT_DARKGREY);
    }

    // Info bar at bottom
    int infoY = mapY + MAP_H + 2;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, infoY);
    disp.setTextSize(1);

    // Scale indicator
    double metersPerDegLat = 111320.0;
    double scaleLat = latRange * metersPerDegLat;
    if (scaleLat > 1000) {
        disp.printf("Z%d ~%.0fkm", zoomLevel, scaleLat / 1000.0);
    } else {
        disp.printf("Z%d ~%.0fm", zoomLevel, scaleLat);
    }

    // Zoom hint + counts
    disp.setCursor(120, infoY);
    disp.printf("z/x:zoom Pt:%d", count);
}
