#include "ui_manager.h"
#include "../i18n/strings.h"
#include <cmath>

// Simulated satellite positions (azimuth 0-360, elevation 0-90, signal 0-50)
// On real hardware these would come from NMEA GSV sentences
struct SimSat {
    float azimuth;   // degrees from north
    float elevation;  // degrees above horizon
    uint8_t snr;      // signal-to-noise ratio (0-50)
};

static SimSat getSimSatellite(int index, uint32_t timeMs) {
    SimSat s;
    // Distribute satellites around the sky, slowly orbiting
    float baseAz = index * 137.5f; // golden angle distribution
    float drift = timeMs / 60000.0f * 15.0f; // 15 deg/min drift
    s.azimuth = fmod(baseAz + drift, 360.0f);
    s.elevation = 15.0f + 55.0f * fabs(sin(index * 0.7f + timeMs / 30000.0f));
    s.snr = (uint8_t)(20 + 25 * fabs(sin(index * 1.3f + timeMs / 20000.0f)));
    return s;
}

void drawSatellites(DisplayManager& disp, const GpsData& gps) {
    int y = disp.contentY() + 2;

    // Constellation view (polar plot) - left half
    // Push center down to avoid N label overlapping status bar
    int cx = 55;
    int radius = 40;
    int cy = y + radius + 12; // 12px margin for "N" label above circle

    // Draw concentric circles (elevation rings)
    disp.drawCircle(cx, cy, radius, TFT_DARKGREY);            // 0° (horizon)
    disp.drawCircle(cx, cy, radius * 2 / 3, TFT_DARKGREY);   // 30°
    disp.drawCircle(cx, cy, radius / 3, TFT_DARKGREY);        // 60°

    // Cross lines (N-S, E-W)
    disp.drawLine(cx - radius, cy, cx + radius, cy, TFT_DARKGREY);
    disp.drawLine(cx, cy - radius, cx, cy + radius, TFT_DARKGREY);

    // Cardinal directions
    disp.setTextSize(1);
    disp.setTextColor(TFT_RED);
    disp.setCursor(cx - 2, cy - radius - 9);
    disp.print("N");
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(cx - 2, cy + radius + 2);
    disp.print("S");
    disp.setCursor(cx + radius + 3, cy - 3);
    disp.print("E");
    disp.setCursor(cx - radius - 8, cy - 3);
    disp.print("W");

    // Center dot (zenith)
    disp.fillCircle(cx, cy, 2, TFT_WHITE);

    // Draw satellite positions on the polar plot
    int numSats = min((int)gps.satellites, 12);
    uint32_t now = millis();

    for (int i = 0; i < numSats; i++) {
        SimSat sat = getSimSatellite(i, now);

        // Convert azimuth/elevation to polar plot x,y
        // elevation 0° = edge (radius), 90° = center (0)
        float r = radius * (1.0f - sat.elevation / 90.0f);
        float azRad = sat.azimuth * M_PI / 180.0f;
        int sx = cx + (int)(r * sinf(azRad));
        int sy = cy - (int)(r * cosf(azRad));

        // Color based on signal strength
        uint16_t satColor;
        if (sat.snr > 35) satColor = TFT_GREEN;
        else if (sat.snr > 20) satColor = TFT_YELLOW;
        else satColor = TFT_RED;

        // Draw satellite dot
        disp.fillCircle(sx, sy, 3, satColor);

        // Draw PRN number inside/beside the dot
        disp.setTextSize(1);
        disp.setTextColor(TFT_WHITE);
        disp.setCursor(sx + 4, sy - 3);
        disp.printf("%d", i + 1);
    }

    // Right side: Info panel
    int rx = 120;
    int ry = disp.contentY() + 2;
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(rx, ry);
    disp.setTextSize(1);
    disp.printf("%s: %d", tr(STR_SATS), gps.satellites);

    ry += 12;
    disp.setCursor(rx, ry);
    disp.printf("%s: %.1f", tr(STR_HDOP), gps.hdop / 10.0);

    ry += 12;
    disp.setCursor(rx, ry);
    if (gps.hasFix) {
        disp.setTextColor(TFT_GREEN);
        disp.print(tr(STR_FIX_OK));
    } else {
        disp.setTextColor(TFT_RED);
        disp.print(tr(STR_NO_FIX));
    }

    ry += 14;
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(rx, ry);
    disp.printf("%s %s", tr(STR_TIME_UTC), gps.utcTime);

    ry += 10;
    disp.setCursor(rx, ry);
    disp.print(gps.utcDate);

    // Signal quality bars (bottom area)
    ry += 14;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(rx, ry);
    disp.print(tr(STR_SNR));

    ry += 10;
    int barW = 6;
    int barGap = 2;
    int maxBars = 12;
    int bars = min((int)gps.satellites, maxBars);

    for (int i = 0; i < maxBars; i++) {
        int bx = rx + i * (barW + barGap);
        int maxH = 20;
        int bh = (i < bars) ? (maxH * (i + 1) / maxBars) + 4 : 2;
        int by = ry + maxH - bh;

        uint16_t color;
        if (i >= bars) {
            color = TFT_DARKGREY;
        } else if (gps.hdop < 20) {
            color = TFT_GREEN;
        } else if (gps.hdop < 50) {
            color = TFT_YELLOW;
        } else {
            color = TFT_RED;
        }

        disp.fillRect(bx, by, barW, bh, color);
    }

    // HDOP quality label
    int qualY = ry + 24;
    disp.setCursor(rx, qualY);
    if (gps.hdop < 15) {
        disp.setTextColor(TFT_GREEN);
        disp.print(tr(STR_EXCELLENT));
    } else if (gps.hdop < 25) {
        disp.setTextColor(TFT_GREEN);
        disp.print(tr(STR_GOOD));
    } else if (gps.hdop < 50) {
        disp.setTextColor(TFT_YELLOW);
        disp.print(tr(STR_MODERATE));
    } else {
        disp.setTextColor(TFT_RED);
        disp.print(tr(STR_POOR));
    }
}
