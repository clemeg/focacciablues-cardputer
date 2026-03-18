#include "ui_manager.h"
#include "../i18n/strings.h"

void drawHelpScreen(DisplayManager& disp) {
    int y = disp.contentY() + 2;

    disp.setTextSize(1);

    // Title
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(2, y);
    disp.print(tr(STR_GUIDE));
    y += 11;

    disp.drawLine(2, y, DISPLAY_WIDTH - 2, y, TFT_DARKGREY);
    y += 3;

    // Key bindings - compact
    auto helpLine = [&](const char* key, uint16_t keyColor, const char* desc) {
        disp.setTextColor(keyColor);
        disp.setCursor(2, y);
        disp.print(key);
        disp.setTextColor(TFT_WHITE);
        disp.setCursor(44, y);
        disp.print(desc);
        y += 9;
    };

    helpLine("TAB",    TFT_YELLOW, tr(STR_CYCLE_SCREENS));
    helpLine("G0",     TFT_RED,    tr(STR_HOLD_3S_SOS));
    helpLine("G0",     TFT_RED,    tr(STR_HOLD_3S_CANCEL));
    helpLine("M",      TFT_GREEN,  tr(STR_PLACE_WP));
    helpLine("z/x",    TFT_CYAN,   tr(STR_ZOOM_INOUT));
    helpLine("SPACE",  TFT_GREEN,  tr(STR_REC_HOLD_SPACE));

    y += 1;
    disp.drawLine(2, y, DISPLAY_WIDTH - 2, y, TFT_DARKGREY);
    y += 3;

    // Screens overview - 3 rows of 3
    const char* names[] = {
        "Dash", "Trail", "Elev",
        "Sats", "LoRa",  "SOS",
        "World", "Setup", "Help"
    };
    for (int i = 0; i < 9; i++) {
        int col = i % 3;
        int row = i / 3;
        int sx = 2 + col * 80;
        int sy = y + row * 10;

        disp.setTextColor(TFT_CYAN);
        disp.setCursor(sx, sy);
        disp.printf("%d", i + 1);
        disp.setTextColor(TFT_DARKGREY);
        disp.setCursor(sx + 8, sy);
        disp.print(names[i]);
    }
}
