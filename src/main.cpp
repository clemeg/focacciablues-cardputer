#include <M5Cardputer.h>
#include "config.h"
#include "types.h"
#include "gps/gps_manager.h"
#include "lora/lora_manager.h"
#include "lora/lora_protocol.h"
#include "sos/sos_manager.h"
#include "display/display_manager.h"
#include "ui/ui_manager.h"
#include "storage/storage_manager.h"
#include "i18n/strings.h"

Language currentLanguage = LANG_EN;

static GpsManager gpsManager;
static LoRaManager loraManager;
static SosManager sosManager;
static DisplayManager displayManager;
static UiManager uiManager;
static StorageManager storageManager;
static AppSettings appSettings;

static uint8_t loraRxBuf[PROTOCOL_MAX_PACKET];
static uint32_t lastBeaconMs = 0;
static uint32_t lastLoRaPollMs = 0;
#define LORA_POLL_INTERVAL_MS 100

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg);
    Serial.begin(115200);

    Serial.println("=================================");
    Serial.printf( "  Cardputer SOS Firmware %s\n", FW_VERSION);
    Serial.println("=================================");
    Serial.printf("[MAIN] Detected board: %d\n", (int)M5.getBoard());

    // Load settings (SD init with correct CS pin to avoid GPIO 11 conflict)
    storageManager.begin();
    storageManager.loadSettings(appSettings);
    currentLanguage = appSettings.language;

    // Initialize display
    displayManager.begin();
    displayManager.clear();
    displayManager.drawCenteredText("Cardputer SOS", 20, TFT_CYAN, 2);
    displayManager.drawCenteredText(FW_VERSION, 38, TFT_DARKGREY);
    displayManager.drawCenteredText("Initializing...", 60, TFT_WHITE);
    displayManager.pushSprite();

    // Initialize GPS
    gpsManager.begin();

    // Launch GPS task on Core 0
    xTaskCreatePinnedToCore(
        gpsTaskFunction,
        "gps_task",
        GPS_TASK_STACK_SIZE,
        &gpsManager,
        GPS_TASK_PRIORITY,
        NULL,
        GPS_TASK_CORE
    );
    Serial.println("[MAIN] GPS task started on Core 0");

    // Initialize LoRa
    bool loraOk = loraManager.begin();
    if (loraOk) {
        loraManager.startReceive();
    }

    // Initialize SD card using LoRa's SPI bus (shared pins: CLK=40, MOSI=14, MISO=39)
    storageManager.initSd(loraManager.getSpi());

    // Initialize SOS Manager
    sosManager.begin(&loraManager, &gpsManager, appSettings.deviceId, appSettings.deviceName);

    // Initialize UI
    uiManager.begin(&displayManager, &gpsManager, &loraManager,
                     &sosManager, &appSettings, &storageManager);

    // Show init result
    displayManager.clear();
    displayManager.drawCenteredText("Cardputer SOS", 20, TFT_CYAN, 2);
    displayManager.drawCenteredText(FW_VERSION, 38, TFT_DARKGREY);

    displayManager.setCursor(20, 55);
    displayManager.setTextSize(1);
    displayManager.setTextColor(TFT_GREEN);
    displayManager.print("GPS: OK");

    displayManager.setCursor(120, 55);
    displayManager.setTextColor(loraOk ? TFT_GREEN : TFT_RED);
    displayManager.printf("LoRa: %s", loraOk ? "OK" : "FAIL");

    displayManager.setCursor(20, 70);
    displayManager.setTextColor(TFT_WHITE);
    displayManager.printf("ID: %08X", appSettings.deviceId);

    displayManager.setCursor(20, 90);
    displayManager.setTextColor(TFT_DARKGREY);
    displayManager.print("Press any key...");
    displayManager.pushSprite();

    // Wait for keypress or timeout
    uint32_t startWait = millis();
    while (millis() - startWait < 3000) {
        M5Cardputer.update();
        if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
            break;
        }
        delay(50);
    }

    Serial.println("[MAIN] Setup complete, entering main loop");
}

void loop() {
    sosManager.update();

    // Poll LoRa for incoming messages
    if (millis() - lastLoRaPollMs >= LORA_POLL_INTERVAL_MS) {
        lastLoRaPollMs = millis();

        if (loraManager.isInitialized() && sosManager.getState() != SOS_ACTIVE) {
            size_t receivedLen = 0;
            if (loraManager.receive(loraRxBuf, sizeof(loraRxBuf), receivedLen)) {
                LoRaMessage msg = {};
                if (LoRaProtocol::decode(loraRxBuf, receivedLen, msg)) {
                    msg.rssi = loraManager.getLastRSSI();
                    msg.snr = loraManager.getLastSNR();
                    msg.incoming = true;
                    sosManager.processIncoming(msg);
                    uiManager.addLoRaMessage(msg);
                }
            }
        }
    }

    // Beacon mode
    if (appSettings.beaconEnabled && loraManager.isInitialized() &&
        sosManager.getState() == SOS_IDLE) {
        if (millis() - lastBeaconMs >= appSettings.beaconIntervalMs) {
            lastBeaconMs = millis();

            GpsData gpsData;
            gpsManager.getGpsData(gpsData);

            if (gpsData.hasFix) {
                LoRaMessage beacon = {};
                beacon.type = MSG_BEACON;
                beacon.deviceId = appSettings.deviceId;
                beacon.lat = gpsData.lat;
                beacon.lon = gpsData.lon;
                beacon.altitude = gpsData.altitude;
                beacon.battery = (uint8_t)M5.Power.getBatteryLevel();
                strncpy(beacon.text, appSettings.deviceName, sizeof(beacon.text));
                beacon.incoming = false;

                uint8_t buf[PROTOCOL_MAX_PACKET];
                size_t len;
                if (appSettings.meshtasticMode) {
                    len = LoRaProtocol::encodeMeshtastic(beacon, buf, sizeof(buf));
                } else {
                    len = LoRaProtocol::encode(beacon, buf, sizeof(buf));
                }

                if (len > 0) {
                    loraManager.send(buf, len);
                    uiManager.addLoRaMessage(beacon);
                }
            }
        }
    }

    // Update UI (handles input + rendering)
    uiManager.update();

    delay(10);
}
