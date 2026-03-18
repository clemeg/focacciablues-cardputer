#include "ui_manager.h"
#include "../i18n/strings.h"
#include <cmath>

// Convert speed (km/h) to an RGB565 color on the gradient:
// slow (0-2 km/h) = orange/red
// medium (2-4 km/h) = yellow/white
// fast (4+ km/h) = cyan/blue
static uint16_t speedToColor(double speed) {
    // Clamp to 0-6 range and normalize to 0..1
    float t = (float)speed / 6.0f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint8_t r, g, b;
    if (t < 0.33f) {
        // Orange to yellow  (slow)
        float s = t / 0.33f;
        r = 255;
        g = (uint8_t)(100 + 155 * s);
        b = 0;
    } else if (t < 0.66f) {
        // Yellow to white (medium)
        float s = (t - 0.33f) / 0.33f;
        r = (uint8_t)(255 - 55 * s);
        g = 255;
        b = (uint8_t)(200 * s);
    } else {
        // White to cyan/blue (fast)
        float s = (t - 0.66f) / 0.34f;
        r = (uint8_t)(200 - 200 * s);
        g = (uint8_t)(255 - 55 * s);
        b = 255;
    }

    // Convert to RGB565
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

void drawElevation(DisplayManager& disp, GpsManager& gps, const GpsData& gpsData) {
    // Get track points
    static TrackPoint points[TRACK_BUFFER_SIZE]; // static to avoid 6KB stack overflow
    int count = 0;
    gps.getTrackPoints(points, count, TRACK_BUFFER_SIZE);

    int contentY = disp.contentY();

    if (count < 2) {
        disp.drawCenteredText("Waiting for track data...",
                               contentY + 50, TFT_DARKGREY);
        disp.setTextSize(1);
        disp.setTextColor(TFT_DARKGREY);
        disp.setCursor(2, contentY + 70);
        disp.printf("Points: %d (need 2+)", count);
        return;
    }

    // Graph area
    int graphX = 36;   // left margin for altitude labels
    int graphY = contentY + 4;
    int graphW = DISPLAY_WIDTH - graphX - 4;
    int graphH = DISPLAY_HEIGHT - contentY - 28; // bottom margin for stats

    // Find min/max altitude and max speed
    double minAlt = 99999, maxAlt = -99999;
    double maxSpeed = 0;
    for (int i = 0; i < count; i++) {
        if (points[i].altitude < minAlt) minAlt = points[i].altitude;
        if (points[i].altitude > maxAlt) maxAlt = points[i].altitude;
        if (points[i].speed > maxSpeed) maxSpeed = points[i].speed;
    }

    // Ensure minimum range (20m)
    double altRange = maxAlt - minAlt;
    if (altRange < 20.0) {
        double mid = (maxAlt + minAlt) / 2.0;
        minAlt = mid - 10.0;
        maxAlt = mid + 10.0;
        altRange = 20.0;
    }

    // Add 10% padding
    minAlt -= altRange * 0.1;
    maxAlt += altRange * 0.1;
    altRange = maxAlt - minAlt;

    // Map altitude to Y pixel
    auto altToY = [&](double alt) -> int {
        return graphY + graphH - (int)((alt - minAlt) / altRange * graphH);
    };

    // Draw altitude axis labels
    disp.setTextSize(1);
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(0, graphY);
    disp.printf("%.0f", maxAlt);
    disp.setCursor(0, graphY + graphH - 7);
    disp.printf("%.0f", minAlt);
    // Mid label
    double midAlt = (maxAlt + minAlt) / 2.0;
    disp.setCursor(0, graphY + graphH / 2 - 3);
    disp.printf("%.0f", midAlt);

    // Draw graph border
    disp.drawRect(graphX, graphY, graphW, graphH, TFT_DARKGREY);

    // Draw horizontal grid lines (3 lines)
    for (int i = 1; i < 4; i++) {
        int gy = graphY + i * graphH / 4;
        for (int gx = graphX + 2; gx < graphX + graphW; gx += 4)
            disp.drawPixel(gx, gy, TFT_DARKGREY);
    }

    // Draw filled elevation profile with speed-based coloring
    for (int i = 0; i < count; i++) {
        int px = graphX + 1 + (i * (graphW - 2)) / (count - 1);
        int py = altToY(points[i].altitude);

        // Clamp to graph area
        if (py < graphY + 1) py = graphY + 1;
        if (py > graphY + graphH - 2) py = graphY + graphH - 2;

        uint16_t color = speedToColor(points[i].speed);

        // Draw filled column from bottom to altitude
        int bottomY = graphY + graphH - 1;
        // Fill: dark shade below
        for (int fy = bottomY; fy > py; fy--) {
            // Fade color toward bottom
            float fade = 1.0f - 0.6f * (float)(fy - py) / (float)(bottomY - py);
            uint8_t r = (uint8_t)((((color >> 11) & 0x1F) << 3) * fade);
            uint8_t g = (uint8_t)((((color >> 5) & 0x3F) << 2) * fade);
            uint8_t b = (uint8_t)(((color & 0x1F) << 3) * fade);
            uint16_t fadedColor = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
            disp.drawPixel(px, fy, fadedColor);
        }

        // Top line (bright)
        disp.drawPixel(px, py, color);
        if (py > graphY + 1) disp.drawPixel(px, py - 1, color);
    }

    // Draw connecting line on top for clarity
    for (int i = 1; i < count; i++) {
        int x0 = graphX + 1 + ((i - 1) * (graphW - 2)) / (count - 1);
        int y0 = altToY(points[i - 1].altitude);
        int x1 = graphX + 1 + (i * (graphW - 2)) / (count - 1);
        int y1 = altToY(points[i].altitude);

        if (y0 < graphY + 1) y0 = graphY + 1;
        if (y1 < graphY + 1) y1 = graphY + 1;
        if (y0 > graphY + graphH - 2) y0 = graphY + graphH - 2;
        if (y1 > graphY + graphH - 2) y1 = graphY + graphH - 2;

        uint16_t color = speedToColor(points[i].speed);
        disp.drawLine(x0, y0, x1, y1, color);
    }

    // Current position marker (rightmost point, blinking)
    if (count > 0 && gpsData.hasFix) {
        int curX = graphX + graphW - 2;
        int curY = altToY(gpsData.altitude);
        if (curY < graphY + 1) curY = graphY + 1;
        if (curY > graphY + graphH - 2) curY = graphY + graphH - 2;

        bool blink = (millis() / 500) % 2 == 0;
        if (blink) {
            disp.fillCircle(curX, curY, 2, TFT_RED);
        } else {
            disp.fillCircle(curX, curY, 2, TFT_YELLOW);
        }
    }

    // Bottom stats bar
    int statsY = graphY + graphH + 3;
    disp.setTextSize(1);

    // Current altitude
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(2, statsY);
    disp.printf("%.0fm", gpsData.altitude);

    // Gain (max - min recorded)
    disp.setTextColor(TFT_GREEN);
    disp.setCursor(50, statsY);
    disp.printf("+%.0fm", maxAlt - minAlt - altRange * 0.2); // subtract padding

    // Speed legend
    disp.setCursor(110, statsY);
    // Draw mini color bar legend
    for (int i = 0; i < 40; i++) {
        float spd = (float)i / 40.0f * 6.0f;
        uint16_t c = speedToColor(spd);
        disp.drawPixel(110 + i, statsY + 3, c);
        disp.drawPixel(110 + i, statsY + 4, c);
    }
    disp.setTextColor(TFT_ORANGE);
    disp.setCursor(110, statsY + 7);
    disp.print("slow");
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(135, statsY + 7);
    disp.print("fast");

    // Points count
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(170, statsY);
    disp.printf("%d pts", count);
}
