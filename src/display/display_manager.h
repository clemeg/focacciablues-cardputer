#pragma once

#include <M5Cardputer.h>
#include "../types.h"
#include "../config.h"

class DisplayManager {
public:
    void begin();
    void clear();
    void pushSprite();

    // Status bar
    void drawStatusBar(const GpsData& gps, uint8_t battery, bool loraOk, SosState sosState, Screen currentScreen, bool recording = false);

    // Helpers
    void drawCenteredText(const char* text, int y, uint16_t color = TFT_WHITE, int fontSize = 1);
    void fillRect(int x, int y, int w, int h, uint16_t color);
    void drawRect(int x, int y, int w, int h, uint16_t color);
    void drawLine(int x0, int y0, int x1, int y1, uint16_t color);
    void drawPixel(int x, int y, uint16_t color);
    void drawCircle(int x, int y, int r, uint16_t color);
    void fillCircle(int x, int y, int r, uint16_t color);
    void setCursor(int x, int y);
    void setTextColor(uint16_t color, uint16_t bg = TFT_BLACK);
    void setTextSize(int size);
    void print(const char* text);
    void printf(const char* fmt, ...);

    M5Canvas& canvas() { return _canvas; }

    // Content area starts below status bar
    int contentY() { return STATUS_BAR_HEIGHT + 1; }
    int contentHeight() { return DISPLAY_HEIGHT - STATUS_BAR_HEIGHT - 1; }

private:
    M5Canvas _canvas{&M5Cardputer.Display};
};
