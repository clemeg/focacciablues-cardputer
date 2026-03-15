#include "ui_manager.h"
#include "../i18n/strings.h"
#include <cmath>

void drawSatellites(DisplayManager& disp, const GpsData& gps) {
    int y = disp.contentY() + 2;

    // Constellation view (polar plot) - left half
    int cx = 55;
    int cy = y + 50;
    int radius = 45;

    // Draw concentric circles (elevation rings)
    disp.drawCircle(cx, cy, radius, TFT_DARKGREY);       // 0 deg elevation (horizon)
    disp.drawCircle(cx, cy, radius * 2 / 3, TFT_DARKGREY); // 30 deg
    disp.drawCircle(cx, cy, radius / 3, TFT_DARKGREY);     // 60 deg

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

    // Note: TinyGPSPlus doesn't give per-satellite azimuth/elevation
    // We show the satellite count and signal quality instead

    // Right side: Info panel
    int rx = 120;
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(rx, y);
    disp.setTextSize(1);
    disp.printf("%s: %d", tr(STR_SATS), gps.satellites);

    y += 12;
    disp.setCursor(rx, y);
    disp.printf("%s: %.1f", tr(STR_HDOP), gps.hdop / 10.0);

    y += 12;
    disp.setCursor(rx, y);
    if (gps.hasFix) {
        disp.setTextColor(TFT_GREEN);
        disp.print(tr(STR_FIX_OK));
    } else {
        disp.setTextColor(TFT_RED);
        disp.print(tr(STR_NO_FIX));
    }

    y += 14;
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(rx, y);
    disp.printf("%s %s", tr(STR_TIME_UTC), gps.utcTime);

    y += 10;
    disp.setCursor(rx, y);
    disp.print(gps.utcDate);

    // Signal quality bars (bottom area)
    y += 14;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(rx, y);
    disp.print("Signal:");

    y += 10;
    // Draw signal strength bars based on satellite count
    int barW = 6;
    int barGap = 2;
    int maxBars = 12;
    int bars = min((int)gps.satellites, maxBars);

    for (int i = 0; i < maxBars; i++) {
        int bx = rx + i * (barW + barGap);
        int maxH = 20;
        int bh = (i < bars) ? (maxH * (i + 1) / maxBars) + 4 : 2;
        int by = y + maxH - bh;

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
    int qualY = y + 24;
    disp.setCursor(rx, qualY);
    if (gps.hdop < 15) {
        disp.setTextColor(TFT_GREEN);
        disp.print("Excellent");
    } else if (gps.hdop < 25) {
        disp.setTextColor(TFT_GREEN);
        disp.print("Good");
    } else if (gps.hdop < 50) {
        disp.setTextColor(TFT_YELLOW);
        disp.print("Moderate");
    } else {
        disp.setTextColor(TFT_RED);
        disp.print("Poor");
    }
}
