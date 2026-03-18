#include "ui_manager.h"
#include "../i18n/strings.h"
#include "../utils/solar.h"
#include <cmath>

// Draw a mini compass rose with heading indicator
static void drawCompass(DisplayManager& disp, int cx, int cy, int r, double heading) {
    // Outer circle
    disp.drawCircle(cx, cy, r, TFT_DARKGREY);

    // Cardinal ticks
    disp.drawLine(cx, cy - r, cx, cy - r + 2, TFT_RED);   // N (red)
    disp.drawLine(cx, cy + r, cx, cy + r - 2, TFT_DARKGREY); // S
    disp.drawLine(cx + r, cy, cx + r - 2, cy, TFT_DARKGREY); // E
    disp.drawLine(cx - r, cy, cx - r + 2, cy, TFT_DARKGREY); // W

    // N label
    disp.setTextSize(1);
    disp.setTextColor(TFT_RED);
    disp.setCursor(cx - 2, cy - r - 8);
    disp.print("N");

    // Heading arrow
    float rad = heading * PI / 180.0;
    int ax = (int)((r - 3) * sin(rad));
    int ay = (int)(-(r - 3) * cos(rad));
    disp.drawLine(cx, cy, cx + ax, cy + ay, TFT_CYAN);
    // Arrow tip
    disp.fillCircle(cx + ax, cy + ay, 1, TFT_YELLOW);
    // Center dot
    disp.fillCircle(cx, cy, 1, TFT_WHITE);
}


void drawDashboard(DisplayManager& disp, const GpsData& gps, bool recording) {
    int y = disp.contentY();
    disp.setTextSize(1);

    // === LEFT COLUMN (coordinates + stats) ===
    int leftW = 148; // left portion width

    // GPS Fix indicator - compact
    y += 2;
    if (gps.hasFix) {
        disp.fillCircle(6, y + 3, 3, TFT_GREEN);
    } else {
        disp.fillCircle(6, y + 3, 3, TFT_RED);
    }
    disp.setTextColor(gps.hasFix ? TFT_GREEN : TFT_RED);
    disp.setCursor(12, y);
    disp.print(gps.hasFix ? tr(STR_FIX_OK) : tr(STR_NO_FIX));
    if (!gps.hasFix && gps.fixAgeMs > 0) {
        disp.setTextColor(TFT_YELLOW);
        disp.printf(" %ds", gps.fixAgeMs / 1000);
    }
    y += 11;

    // Coordinates - slightly larger feel with labels
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, y);
    disp.print(tr(STR_LAT));
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(24, y);
    disp.printf("%.6f", gps.lat);
    y += 10;

    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, y);
    disp.print(tr(STR_LON));
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(24, y);
    disp.printf("%.6f", gps.lon);
    y += 11;

    // Alt + Speed on same line
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(2, y);
    disp.printf("%.0fm", gps.altitude);
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(40, y);
    disp.print("|");
    disp.setTextColor(TFT_YELLOW);
    disp.setCursor(48, y);
    disp.printf("%.1f km/h", gps.speed);
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(108, y);
    disp.print("|");
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(116, y);
    disp.printf("%.0f*", gps.course);
    y += 12;

    // Divider
    disp.drawLine(2, y, leftW - 2, y, TFT_DARKGREY);
    y += 3;

    // Stats row 1: Sats, HDOP
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(2, y);
    disp.printf("%s:%d", tr(STR_SATS), gps.satellites);
    disp.setCursor(55, y);
    disp.printf("%s:%.1f", tr(STR_HDOP), gps.hdop / 10.0);
    y += 10;

    // Stats row 2: UTC time, Distance
    disp.setTextColor(TFT_YELLOW);
    disp.setCursor(2, y);
    disp.printf("%s %s", tr(STR_TIME_UTC), gps.utcTime);
    y += 10;

    disp.setTextColor(TFT_GREEN);
    disp.setCursor(2, y);
    disp.printf("%s: %.2f km", tr(STR_DISTANCE), gps.totalDistance);
    y += 10;

    // Sunrise/sunset (calculated from GPS position + date)
    if (gps.hasFix && gps.utcDate[0] != '0') {
        int yr = 0, mo = 0, da = 0;
        sscanf(gps.utcDate, "%d-%d-%d", &yr, &mo, &da);
        if (yr > 2000) {
            SolarTimes st = calcSunriseSunset(gps.lat, gps.lon, yr, mo, da);
            if (st.valid) {
                int hr = 0, mn = 0;
                sscanf(gps.utcTime, "%d:%d", &hr, &mn);
                int minsLeft = minutesUntilSunset(st.sunsetHour, hr, mn);

                int minsToRise = minutesUntilSunset(st.sunriseHour, hr, mn);
                // Sunrise is tomorrow if it's negative and we're past sunset
                if (minsToRise < 0) minsToRise += 24 * 60;

                disp.setCursor(2, y);
                if (minsLeft > 0) {
                    // Daytime: yellow > orange (golden hour ~60min) > red (<30min)
                    uint16_t sc = TFT_YELLOW;
                    if (minsLeft <= 60) sc = TFT_ORANGE;
                    if (minsLeft <= 30) sc = TFT_RED;
                    disp.setTextColor(sc);
                    disp.printf("Sunset -%dh%02d", minsLeft / 60, minsLeft % 60);
                } else {
                    // Nighttime: show countdown to sunrise
                    disp.setTextColor(TFT_DARKGREY);
                    disp.printf("Sunrise -%dh%02d", minsToRise / 60, minsToRise % 60);
                }
            }
        }
    }

    // === RIGHT COLUMN (compass) ===
    int rx = 152;

    // Compass rose
    int compassCx = rx + 42;
    int compassCy = disp.contentY() + 35;
    drawCompass(disp, compassCx, compassCy, 16, gps.course);

    // Heading label below compass
    disp.setTextSize(1);
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(rx, compassCy + 22);
    // Cardinal direction from heading
    const char* dirs[] = {"N","NE","E","SE","S","SW","W","NW"};
    int dirIdx = ((int)(gps.course + 22.5) % 360) / 45;
    disp.printf("%s %.0f", dirs[dirIdx], gps.course);

    // Speed bar visualization
    int barY = compassCy + 34;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(rx, barY);
    disp.print(tr(STR_SPEED));
    barY += 9;
    int maxBarW = DISPLAY_WIDTH - rx - 6;
    int barW = (int)(gps.speed / 6.0 * maxBarW);
    if (barW > maxBarW) barW = maxBarW;
    if (barW < 1) barW = 1;
    // Color based on speed
    uint16_t spdColor = TFT_ORANGE;
    if (gps.speed > 2.0) spdColor = TFT_YELLOW;
    if (gps.speed > 4.0) spdColor = TFT_CYAN;
    disp.fillRect(rx, barY, barW, 5, spdColor);
    disp.drawRect(rx, barY, maxBarW, 5, TFT_DARKGREY);

    // Altitude bar
    barY += 10;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(rx, barY);
    disp.print(tr(STR_ALT));
    barY += 9;
    // Normalize altitude roughly (2000-3000m range for demo)
    int altBarW = (int)((gps.altitude - 2000.0) / 1000.0 * maxBarW);
    if (altBarW > maxBarW) altBarW = maxBarW;
    if (altBarW < 1) altBarW = 1;
    disp.fillRect(rx, barY, altBarW, 5, TFT_GREEN);
    disp.drawRect(rx, barY, maxBarW, 5, TFT_DARKGREY);

    // Navigation hint at bottom
    int hintY = DISPLAY_HEIGHT - 10;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, hintY);
    if (recording) {
        disp.print("[SPC 2s]:stop [M]:mark [G0]:SOS");
    } else {
        disp.print("[SPC 2s]:rec [M]:mark [G0]:SOS");
    }
}
