#include "ui_manager.h"
#include "../i18n/strings.h"

void drawDashboard(DisplayManager& disp, const GpsData& gps) {
    int y = disp.contentY() + 2;
    disp.setTextSize(1);

    // GPS Fix status
    if (gps.hasFix) {
        disp.setTextColor(TFT_GREEN);
        disp.setCursor(2, y);
        disp.print(tr(STR_FIX_OK));
    } else {
        disp.setTextColor(TFT_RED);
        disp.setCursor(2, y);
        disp.print(tr(STR_NO_FIX));
        if (gps.fixAgeMs > 0) {
            disp.setTextColor(TFT_YELLOW);
            disp.printf(" (%ds %s)", gps.fixAgeMs / 1000, tr(STR_AGO));
        }
    }
    y += 12;

    // Coordinates
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(2, y);
    disp.printf("%s: %.6f", tr(STR_LAT), gps.lat);
    y += 10;

    disp.setCursor(2, y);
    disp.printf("%s: %.6f", tr(STR_LON), gps.lon);
    y += 10;

    // Altitude
    disp.setCursor(2, y);
    disp.printf("%s: %.0fm", tr(STR_ALT), gps.altitude);

    // Speed (right column)
    disp.setCursor(130, y);
    disp.printf("%s: %.1f km/h", tr(STR_SPEED), gps.speed);
    y += 10;

    // Heading
    disp.setCursor(2, y);
    disp.printf("%s: %.0f", tr(STR_HEADING), gps.course);

    // Draw compass indicator
    {
        int cx = 210, cy = y + 4;
        float rad = gps.course * PI / 180.0;
        int dx = (int)(8 * sin(rad));
        int dy = (int)(-8 * cos(rad));
        disp.drawLine(cx, cy, cx + dx, cy + dy, TFT_CYAN);
        disp.drawPixel(cx + dx, cy + dy, TFT_RED);
    }
    y += 12;

    // Divider
    disp.drawLine(2, y, DISPLAY_WIDTH - 2, y, TFT_DARKGREY);
    y += 3;

    // Bottom row: Sats, HDOP, UTC, Distance
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(2, y);
    disp.printf("%s:%d", tr(STR_SATS), gps.satellites);

    disp.setCursor(55, y);
    disp.printf("%s:%.1f", tr(STR_HDOP), gps.hdop / 10.0);

    disp.setCursor(115, y);
    disp.setTextColor(TFT_YELLOW);
    disp.printf("%s %s", tr(STR_TIME_UTC), gps.utcTime);
    y += 10;

    disp.setTextColor(TFT_GREEN);
    disp.setCursor(2, y);
    disp.printf("%s: %.2f km", tr(STR_DISTANCE), gps.totalDistance);

    // Navigation hint at bottom
    y = DISPLAY_HEIGHT - 10;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, y);
    disp.print("[TAB]:next [1-6]:screen [Fn+S]:SOS");
}
