#include "display_manager.h"
#include "../i18n/strings.h"
#include <cstdarg>

void DisplayManager::begin() {
    _canvas.createSprite(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    _canvas.setTextWrap(false);
    _canvas.setSwapBytes(true);
    clear();
    pushSprite();
    Serial.println("[DISPLAY] Sprite initialized");
}

void DisplayManager::clear() {
    _canvas.fillSprite(TFT_BLACK);
}

void DisplayManager::pushSprite() {
    _canvas.pushSprite(0, 0);
}

void DisplayManager::drawStatusBar(const GpsData& gps, uint8_t battery,
                                    bool loraOk, SosState sosState,
                                    Screen currentScreen, bool recording) {
    // Background
    uint16_t bgColor = (sosState == SOS_ACTIVE) ?
        ((millis() / SOS_FLASH_INTERVAL_MS) % 2 == 0 ? TFT_RED : TFT_DARKGREY) :
        TFT_DARKGREY;
    _canvas.fillRect(0, 0, DISPLAY_WIDTH, STATUS_BAR_HEIGHT, bgColor);

    _canvas.setTextSize(1);
    _canvas.setTextColor(TFT_WHITE, bgColor);

    // Screen name (left)
    _canvas.setCursor(2, 3);
    if (currentScreen < SCREEN_COUNT) {
        _canvas.print(tr((StringId)(STR_DASHBOARD + currentScreen)));
    }

    // GPS indicator
    int xPos = 80;
    if (gps.hasFix) {
        _canvas.setTextColor(TFT_GREEN, bgColor);
        _canvas.setCursor(xPos, 3);
        _canvas.printf("G:%d", gps.satellites);
    } else {
        _canvas.setTextColor(TFT_RED, bgColor);
        _canvas.setCursor(xPos, 3);
        _canvas.print("G:--");
    }

    // LoRa indicator
    xPos = 120;
    _canvas.setTextColor(loraOk ? TFT_CYAN : TFT_RED, bgColor);
    _canvas.setCursor(xPos, 3);
    _canvas.print(loraOk ? "L:OK" : "L:--");

    // SOS indicator with padded red background
    if (sosState == SOS_ACTIVE) {
        xPos = 149;
        _canvas.fillRect(xPos, 1, 28, 12, TFT_RED);
        _canvas.setTextColor(TFT_WHITE, TFT_RED);
        _canvas.setCursor(xPos + 2, 3);
        _canvas.print("SOS!");
    }
    // Recording indicator
    else if (recording) {
        xPos = 150;
        bool blink = (millis() / 500) % 2 == 0;
        if (blink) {
            _canvas.fillCircle(xPos + 3, 7, 3, TFT_RED);
        }
        _canvas.setTextColor(TFT_RED, bgColor);
        _canvas.setCursor(xPos + 8, 3);
        _canvas.print("REC");
    }

    // Battery (right)
    xPos = 195;
    uint16_t battColor = battery > 30 ? TFT_GREEN : (battery > 10 ? TFT_YELLOW : TFT_RED);
    _canvas.setTextColor(battColor, bgColor);
    _canvas.setCursor(xPos, 3);
    _canvas.printf("B:%d%%", battery);

    // Divider line
    _canvas.drawFastHLine(0, STATUS_BAR_HEIGHT, DISPLAY_WIDTH, TFT_DARKGREY);
}

void DisplayManager::drawCenteredText(const char* text, int y, uint16_t color, int fontSize) {
    _canvas.setTextSize(fontSize);
    _canvas.setTextColor(color, TFT_BLACK);
    int w = _canvas.textWidth(text);
    _canvas.setCursor((DISPLAY_WIDTH - w) / 2, y);
    _canvas.print(text);
}

void DisplayManager::fillRect(int x, int y, int w, int h, uint16_t color) {
    _canvas.fillRect(x, y, w, h, color);
}
void DisplayManager::drawRect(int x, int y, int w, int h, uint16_t color) {
    _canvas.drawRect(x, y, w, h, color);
}
void DisplayManager::drawLine(int x0, int y0, int x1, int y1, uint16_t color) {
    _canvas.drawLine(x0, y0, x1, y1, color);
}
void DisplayManager::drawPixel(int x, int y, uint16_t color) {
    _canvas.drawPixel(x, y, color);
}
void DisplayManager::drawCircle(int x, int y, int r, uint16_t color) {
    _canvas.drawCircle(x, y, r, color);
}
void DisplayManager::fillCircle(int x, int y, int r, uint16_t color) {
    _canvas.fillCircle(x, y, r, color);
}
void DisplayManager::setCursor(int x, int y) {
    _canvas.setCursor(x, y);
}
void DisplayManager::setTextColor(uint16_t color, uint16_t bg) {
    _canvas.setTextColor(color, bg);
}
void DisplayManager::setTextSize(int size) {
    _canvas.setTextSize(size);
}
void DisplayManager::print(const char* text) {
    _canvas.print(text);
}
void DisplayManager::printf(const char* fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    _canvas.print(buf);
}
