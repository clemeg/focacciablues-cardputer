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
    {"Your broadcast name (Enter to edit)",  "Nome broadcast (Enter per mod.)"},
    {"Display language",                     "Lingua del display"},
    {"Encode for Meshtastic devices",        "Codifica per Meshtastic"},
    {"Send position periodically",           "Invia posizione periodica"},
    {"Range vs speed (7=fast 12=far)",       "Raggio vs vel. (7=vel 12=lont)"},
    {"Turn off display to save battery",     "Spegni schermo per batteria"},
    {"How often GPS track is recorded",      "Intervallo registrazione GPS"},
    {"LoRa radio frequency (EU: 868MHz)",    "Frequenza radio LoRa (EU)"},
    {"LoRa signal bandwidth",                "Larghezza banda LoRa"},
    {"Unique device ID (from MAC)",          "ID dispositivo (dal MAC)"},
};

#define SETTINGS_ITEM_COUNT 10

void drawSettingsScreen(DisplayManager& disp, AppSettings& settings,
                         int selectedItem, bool showInfo) {
    int y = disp.contentY() + 2;
    int itemH = 11;

    struct SettingsItem {
        const char* label;
        char value[20];
        bool editable;
    };

    SettingsItem items[SETTINGS_ITEM_COUNT];

    // 0 - Device Name
    items[0].label = "Name";
    items[0].editable = true;
    snprintf(items[0].value, 20, "%s", settings.deviceName);

    // 1 - Language
    items[1].label = tr(STR_LANGUAGE);
    items[1].editable = true;
    snprintf(items[1].value, 20, "%s",
             settings.language == LANG_EN ? "English" : "Italiano");

    // 2 - Meshtastic mode
    items[2].label = tr(STR_MESHTASTIC);
    items[2].editable = true;
    snprintf(items[2].value, 20, "%s",
             settings.meshtasticMode ? tr(STR_ON) : tr(STR_OFF));

    // 3 - Beacon
    items[3].label = tr(STR_BEACON);
    items[3].editable = true;
    snprintf(items[3].value, 20, "%s",
             settings.beaconEnabled ? tr(STR_ON) : tr(STR_OFF));

    // 4 - Spread Factor
    items[4].label = tr(STR_SPREAD_FACTOR);
    items[4].editable = true;
    snprintf(items[4].value, 20, "< SF%d >", settings.loraSF);

    // 5 - Screen timeout
    items[5].label = tr(STR_SCREEN_TIMEOUT);
    items[5].editable = true;
    snprintf(items[5].value, 20, "< %s >",
             formatTimeout(settings.screenTimeoutSec));

    // 6 - GPS track interval
    items[6].label = tr(STR_GPS_INTERVAL);
    items[6].editable = true;
    snprintf(items[6].value, 20, "< %s >",
             formatGpsInterval(settings.gpsTrackIntervalSec));

    // 7 - Frequency (read-only)
    items[7].label = tr(STR_FREQUENCY);
    items[7].editable = false;
    snprintf(items[7].value, 20, "%.1f MHz", settings.loraFrequency);

    // 8 - Bandwidth (read-only)
    items[8].label = tr(STR_BANDWIDTH);
    items[8].editable = false;
    snprintf(items[8].value, 20, "%.0f kHz", settings.loraBW);

    // 9 - Device ID (read-only)
    items[9].label = "Device ID";
    items[9].editable = false;
    snprintf(items[9].value, 20, "%08X", settings.deviceId);

    // Draw items
    for (int i = 0; i < SETTINGS_ITEM_COUNT && y < DISPLAY_HEIGHT - 10; i++) {
        bool selected = (i == selectedItem);

        if (selected) {
            disp.fillRect(0, y, DISPLAY_WIDTH, itemH, TFT_NAVY);
        }

        disp.setTextSize(1);

        uint16_t labelColor = items[i].editable ? TFT_CYAN : TFT_DARKGREY;
        disp.setTextColor(labelColor, selected ? TFT_NAVY : TFT_BLACK);
        disp.setCursor(2, y + 1);
        disp.print(items[i].label);

        uint16_t valColor = items[i].editable ? TFT_WHITE : TFT_DARKGREY;
        disp.setTextColor(valColor, selected ? TFT_NAVY : TFT_BLACK);
        disp.setCursor(110, y + 1);
        disp.print(items[i].value);

        y += itemH;
    }

    // Info overlay when 'i' is held
    if (showInfo && selectedItem >= 0 && selectedItem < SETTINGS_ITEM_COUNT) {
        int infoY = DISPLAY_HEIGHT - 20;
        disp.fillRect(0, infoY, DISPLAY_WIDTH, 20, TFT_NAVY);
        disp.drawLine(0, infoY, DISPLAY_WIDTH, infoY, TFT_CYAN);
        disp.setTextSize(1);
        disp.setTextColor(TFT_YELLOW, TFT_NAVY);
        disp.setCursor(4, infoY + 3);
        disp.print("i ");
        disp.setTextColor(TFT_WHITE, TFT_NAVY);
        disp.print(settingInfo[selectedItem][currentLanguage]);
    } else {
        int hintY = DISPLAY_HEIGHT - 10;
        disp.setTextColor(TFT_DARKGREY);
        disp.setCursor(2, hintY);
        disp.print("[;/.] [</>]:change [i]:info");
    }
}
