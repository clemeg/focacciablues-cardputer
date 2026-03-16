#include "ui_manager.h"
#include "../i18n/strings.h"

static const char* formatTimeout(uint16_t sec) {
    static char buf[12];
    if (sec == 0) return tr(STR_NEVER);
    if (sec < 60) { snprintf(buf, sizeof(buf), "%ds", sec); return buf; }
    snprintf(buf, sizeof(buf), "%dm", sec / 60);
    return buf;
}

static const char* formatGpsInterval(uint16_t sec) {
    static char buf[12];
    if (sec < 60) { snprintf(buf, sizeof(buf), "%ds", sec); return buf; }
    snprintf(buf, sizeof(buf), "%dm", sec / 60);
    return buf;
}

// Info descriptions [item][language]
static const char* settingInfo[][2] = {
    {"Display language",                    "Lingua del display"},
    {"Encode for Meshtastic devices",       "Codifica per Meshtastic"},
    {"Send position periodically",          "Invia posizione periodica"},
    {"Range vs speed (7=fast 12=far)",      "Raggio vs vel. (7=vel 12=lont)"},
    {"Turn off display to save battery",    "Spegni schermo per batteria"},
    {"How often GPS track is recorded",     "Intervallo registrazione GPS"},
    {"LoRa radio frequency (EU: 868MHz)",   "Frequenza radio LoRa (EU)"},
    {"LoRa signal bandwidth",               "Larghezza banda LoRa"},
    {"Unique device ID (from MAC)",         "ID dispositivo (dal MAC)"},
};

void drawSettingsScreen(DisplayManager& disp, AppSettings& settings,
                         int selectedItem, bool showInfo) {
    int y = disp.contentY() + 2;
    int itemH = 12;

    struct SettingsItem {
        StringId label;
        char value[20];
        bool editable;
    };

    SettingsItem items[9];
    int itemCount = 0;

    // 0 - Language
    items[itemCount].label = STR_LANGUAGE;
    items[itemCount].editable = true;
    snprintf(items[itemCount].value, 20, "%s",
             settings.language == LANG_EN ? "English" : "Italiano");
    itemCount++;

    // 1 - Meshtastic mode
    items[itemCount].label = STR_MESHTASTIC;
    items[itemCount].editable = true;
    snprintf(items[itemCount].value, 20, "%s",
             settings.meshtasticMode ? tr(STR_ON) : tr(STR_OFF));
    itemCount++;

    // 2 - Beacon
    items[itemCount].label = STR_BEACON;
    items[itemCount].editable = true;
    snprintf(items[itemCount].value, 20, "%s",
             settings.beaconEnabled ? tr(STR_ON) : tr(STR_OFF));
    itemCount++;

    // 3 - Spread Factor (single row with < >)
    items[itemCount].label = STR_SPREAD_FACTOR;
    items[itemCount].editable = true;
    snprintf(items[itemCount].value, 20, "< SF%d >", settings.loraSF);
    itemCount++;

    // 4 - Screen timeout
    items[itemCount].label = STR_SCREEN_TIMEOUT;
    items[itemCount].editable = true;
    snprintf(items[itemCount].value, 20, "< %s >",
             formatTimeout(settings.screenTimeoutSec));
    itemCount++;

    // 5 - GPS track interval
    items[itemCount].label = STR_GPS_INTERVAL;
    items[itemCount].editable = true;
    snprintf(items[itemCount].value, 20, "< %s >",
             formatGpsInterval(settings.gpsTrackIntervalSec));
    itemCount++;

    // 6 - Frequency (read-only)
    items[itemCount].label = STR_FREQUENCY;
    items[itemCount].editable = false;
    snprintf(items[itemCount].value, 20, "%.1f MHz", settings.loraFrequency);
    itemCount++;

    // 7 - Bandwidth (read-only)
    items[itemCount].label = STR_BANDWIDTH;
    items[itemCount].editable = false;
    snprintf(items[itemCount].value, 20, "%.0f kHz", settings.loraBW);
    itemCount++;

    // 8 - Device ID (read-only)
    items[itemCount].label = STR_SETTINGS;
    items[itemCount].editable = false;
    snprintf(items[itemCount].value, 20, "ID: %08X", settings.deviceId);
    itemCount++;

    // Draw items
    for (int i = 0; i < itemCount && y < DISPLAY_HEIGHT - 10; i++) {
        bool selected = (i == selectedItem);

        if (selected) {
            disp.fillRect(0, y, DISPLAY_WIDTH, itemH, TFT_NAVY);
        }

        disp.setTextSize(1);

        // Label
        uint16_t labelColor = items[i].editable ? TFT_CYAN : TFT_DARKGREY;
        disp.setTextColor(labelColor, selected ? TFT_NAVY : TFT_BLACK);
        disp.setCursor(2, y + 2);
        disp.print(tr(items[i].label));

        // Value
        uint16_t valColor = items[i].editable ? TFT_WHITE : TFT_DARKGREY;
        disp.setTextColor(valColor, selected ? TFT_NAVY : TFT_BLACK);
        disp.setCursor(120, y + 2);
        disp.print(items[i].value);

        y += itemH;
    }

    // Info overlay when 'i' is held
    if (showInfo && selectedItem >= 0 && selectedItem < itemCount) {
        int infoY = DISPLAY_HEIGHT - 22;
        disp.fillRect(0, infoY, DISPLAY_WIDTH, 22, TFT_NAVY);
        disp.drawLine(0, infoY, DISPLAY_WIDTH, infoY, TFT_CYAN);
        disp.setTextSize(1);
        disp.setTextColor(TFT_YELLOW, TFT_NAVY);
        disp.setCursor(4, infoY + 3);
        disp.print("i ");
        disp.setTextColor(TFT_WHITE, TFT_NAVY);
        disp.print(settingInfo[selectedItem][currentLanguage]);
    } else {
        // Bottom hint
        int hintY = DISPLAY_HEIGHT - 10;
        disp.setTextColor(TFT_DARKGREY);
        disp.setCursor(2, hintY);
        disp.print("[;/.] [</>]:change [i]:info");
    }
}
