#include "ui_manager.h"
#include "../i18n/strings.h"

void drawHelpScreen(DisplayManager& disp) {
    int y = disp.contentY() + 2;

    disp.setTextSize(1);

    // Title
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(2, y);
    disp.print(tr(STR_GUIDE));
    y += 12;

    disp.drawLine(2, y, DISPLAY_WIDTH - 2, y, TFT_DARKGREY);
    y += 3;

    // Key bindings
    disp.setTextColor(TFT_YELLOW);
    disp.setCursor(2, y);
    disp.print("TAB");
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(38, y);
    disp.print(tr(STR_CYCLE_SCREENS));
    y += 10;

    disp.setTextColor(TFT_RED);
    disp.setCursor(2, y);
    disp.print("Fn+S");
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(38, y);
    disp.print(tr(STR_HOLD_3S_SOS));
    y += 10;

    disp.setTextColor(TFT_RED);
    disp.setCursor(2, y);
    disp.print("Fn+C");
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(38, y);
    disp.print(tr(STR_HOLD_3S_CANCEL));
    y += 10;

    disp.setTextColor(TFT_GREEN);
    disp.setCursor(2, y);
    disp.print("M");
    disp.setTextColor(TFT_WHITE);
    disp.setCursor(38, y);
    disp.print(tr(STR_PLACE_WP));
    y += 12;

    // Divider
    disp.drawLine(2, y, DISPLAY_WIDTH - 2, y, TFT_DARKGREY);
    y += 3;

    // Screens overview - compact 4x2
    const char* names[] = {
        "Dash", "Map", "Elev", "Sats",
        "LoRa", "SOS", "Setup", "Help"
    };
    for (int i = 0; i < 8; i++) {
        int col = i % 4;
        int row = i / 4;
        int sx = 2 + col * 60;
        int sy = y + row * 10;

        disp.setTextColor(TFT_CYAN);
        disp.setCursor(sx, sy);
        disp.printf("%d", i + 1);
        disp.setTextColor(TFT_DARKGREY);
        disp.setCursor(sx + 8, sy);
        disp.print(names[i]);
    }
}
