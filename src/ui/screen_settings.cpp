#include "ui_manager.h"
#include "../i18n/strings.h"

void drawSettingsScreen(DisplayManager& disp, AppSettings& settings, int selectedItem) {
    int y = disp.contentY() + 2;
    int itemH = 14;

    struct SettingsItem {
        StringId label;
        char value[20];
    };

    SettingsItem items[8];
    int itemCount = 0;

    // Language
    items[itemCount].label = STR_LANGUAGE;
    snprintf(items[itemCount].value, 20, "%s", settings.language == LANG_EN ? "English" : "Italiano");
    itemCount++;

    // Meshtastic mode
    items[itemCount].label = STR_MESHTASTIC;
    snprintf(items[itemCount].value, 20, "%s", settings.meshtasticMode ? tr(STR_ON) : tr(STR_OFF));
    itemCount++;

    // Beacon
    items[itemCount].label = STR_BEACON;
    snprintf(items[itemCount].value, 20, "%s", settings.beaconEnabled ? tr(STR_ON) : tr(STR_OFF));
    itemCount++;

    // Spreading Factor
    items[itemCount].label = STR_SPREAD_FACTOR;
    snprintf(items[itemCount].value, 20, "SF%d (+)", settings.loraSF);
    itemCount++;

    // SF decrease
    items[itemCount].label = STR_SPREAD_FACTOR;
    snprintf(items[itemCount].value, 20, "SF%d (-)", settings.loraSF);
    itemCount++;

    // Frequency
    items[itemCount].label = STR_FREQUENCY;
    snprintf(items[itemCount].value, 20, "%.1f MHz", settings.loraFrequency);
    itemCount++;

    // Bandwidth
    items[itemCount].label = STR_BANDWIDTH;
    snprintf(items[itemCount].value, 20, "%.0f kHz", settings.loraBW);
    itemCount++;

    // Device ID
    items[itemCount].label = STR_SETTINGS;
    snprintf(items[itemCount].value, 20, "ID: %08X", settings.deviceId);
    itemCount++;

    // Draw items
    for (int i = 0; i < itemCount && y < DISPLAY_HEIGHT - 10; i++) {
        bool selected = (i == selectedItem);

        if (selected) {
            disp.fillRect(0, y, DISPLAY_WIDTH, itemH, TFT_NAVY);
        }

        disp.setTextSize(1);
        disp.setTextColor(TFT_CYAN, selected ? TFT_NAVY : TFT_BLACK);
        disp.setCursor(2, y + 3);
        disp.print(tr(items[i].label));

        disp.setTextColor(TFT_WHITE, selected ? TFT_NAVY : TFT_BLACK);
        disp.setCursor(130, y + 3);
        disp.print(items[i].value);

        y += itemH;
    }

    // Bottom hint
    int hintY = DISPLAY_HEIGHT - 10;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, hintY);
    disp.print("[;/.]:up/dn [ENTER]:toggle");
}
