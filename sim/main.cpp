// Native SDL2 Simulator for Cardputer SOS Firmware
// This file replaces src/main.cpp for the native build.
// It initializes SDL2 and runs the firmware's setup/loop in the SDL event loop.

#include <M5Cardputer.h>
#include "../src/config.h"
#include "../src/types.h"
#include "../src/gps/gps_manager.h"
#include "../src/lora/lora_manager.h"
#include "../src/lora/lora_protocol.h"
#include "../src/sos/sos_manager.h"
#include "../src/display/display_manager.h"
#include "../src/ui/ui_manager.h"
#include "../src/storage/storage_manager.h"
#include "../src/i18n/strings.h"

// Global language setting
Language currentLanguage = LANG_EN;

// Module instances
static GpsManager gpsManager;
static LoRaManager loraManager;
static SosManager sosManager;
static DisplayManager displayManager;
static UiManager uiManager;
static StorageManager storageManager;
static AppSettings appSettings;

static uint32_t lastLoRaPollMs = 0;

// Forward declarations
extern "C" void simToggleGps();
static void simInjectLoRaMessage();

static void setup() {
    auto cfg = M5Config{};
    M5Cardputer.begin(cfg);

    printf("=================================\n");
    printf("  Cardputer SOS Firmware v1.0\n");
    printf("  ** NATIVE SIMULATOR MODE **\n");
    printf("=================================\n");

    storageManager.begin();
    storageManager.loadSettings(appSettings);
    currentLanguage = appSettings.language;

    displayManager.begin();
    displayManager.clear();
    displayManager.drawCenteredText("Cardputer SOS", 30, TFT_CYAN, 2);
    displayManager.drawCenteredText("SIMULATOR", 55, TFT_YELLOW, 2);
    displayManager.drawCenteredText("Press any key...", 90, TFT_DARKGREY);
    displayManager.pushSprite();

    gpsManager.begin();
    printf("[MAIN] GPS simulation active\n");

    loraManager.begin();

    sosManager.begin(&loraManager, &gpsManager, appSettings.deviceId);
    uiManager.begin(&displayManager, &gpsManager, &loraManager,
                     &sosManager, &appSettings, &storageManager);

    delay(1000);
    printf("[MAIN] Setup complete, entering main loop\n");
}

static void loop() {
    sosManager.update();

    if (millis() - lastLoRaPollMs >= 100) {
        lastLoRaPollMs = millis();
    }

    uiManager.update();
    delay(16); // ~60fps
}

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    setup();

    printf("\n[SIM] Running... Close window or Cmd+Q to quit\n");
    printf("[SIM] Alt+G = toggle GPS, Alt+L = inject LoRa message\n");
    printf("[SIM] M = place waypoint, TAB/1-8 = screens\n\n");

    while (true) {
        if (!SimBackend::pollEvents()) break;

        // Simulator-specific hotkeys: Ctrl+G and Ctrl+L
        auto ks = SimBackend::getKeyState();
        if (ks.fn) {
            static bool gTriggered = false, lTriggered = false;
            bool gDown = SimBackend::isKeyPressed('g');
            bool lDown = SimBackend::isKeyPressed('l');
            if (gDown && !gTriggered) { simToggleGps(); gTriggered = true; }
            if (!gDown) gTriggered = false;
            if (lDown && !lTriggered) { simInjectLoRaMessage(); lTriggered = true; }
            if (!lDown) lTriggered = false;
        }

        loop();
    }

    SimBackend::shutdown();
    return 0;
}

// Inject a fake LoRa message for testing
static void simInjectLoRaMessage() {
    static int msgNum = 0;
    LoRaMessage msg = {};
    msg.type = (msgNum % 3 == 0) ? MSG_SOS : (msgNum % 3 == 1) ? MSG_BEACON : MSG_TEXT;
    msg.deviceId = 0xDEAD0000 + msgNum;
    msg.lat = 46.6200 + (msgNum % 5) * 0.001;
    msg.lon = 12.3000 + (msgNum % 7) * 0.001;
    msg.altitude = 2400 + msgNum * 10;
    msg.battery = 80 - msgNum * 5;
    msg.rssi = -70 - msgNum * 3;
    msg.snr = 8.0;
    msg.incoming = true;

    if (msg.type == MSG_TEXT) {
        snprintf(msg.text, sizeof(msg.text), "Help needed at ridge #%d", msgNum);
    }

    uiManager.addLoRaMessage(msg);
    printf("[SIM] Injected LoRa message #%d (type=%d)\n", msgNum, msg.type);
    msgNum++;
}
