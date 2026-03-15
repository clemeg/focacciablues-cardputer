#include "ui_manager.h"
#include "../i18n/strings.h"

void drawLoRaScreen(DisplayManager& disp, LoRaMessage* messages, int msgCount,
                     bool loraOk, int16_t lastRSSI) {
    int y = disp.contentY() + 2;

    // Header
    disp.setTextSize(1);
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(2, y);
    disp.printf("%s (%d)", tr(STR_LORA_MESSAGES), msgCount);

    if (loraOk) {
        disp.setCursor(160, y);
        disp.setTextColor(TFT_GREEN);
        disp.printf("%s: %d", tr(STR_LORA_RSSI), lastRSSI);
    }

    y += 12;
    disp.drawLine(2, y, DISPLAY_WIDTH - 2, y, TFT_DARKGREY);
    y += 2;

    if (msgCount == 0) {
        disp.drawCenteredText(tr(STR_LORA_NO_MESSAGES),
                               disp.contentY() + disp.contentHeight() / 2,
                               TFT_DARKGREY);
    } else {
        // Show last messages that fit on screen
        int maxVisible = (disp.contentHeight() - 30) / 12;
        int startIdx = max(0, msgCount - maxVisible);

        for (int i = startIdx; i < msgCount && y < DISPLAY_HEIGHT - 16; i++) {
            LoRaMessage& msg = messages[i];

            // Direction indicator
            disp.setCursor(2, y);
            if (msg.incoming) {
                disp.setTextColor(TFT_GREEN);
                disp.print("<");
            } else {
                disp.setTextColor(TFT_YELLOW);
                disp.print(">");
            }

            // Message type icon
            disp.setCursor(10, y);
            switch (msg.type) {
                case MSG_SOS:
                    disp.setTextColor(TFT_RED);
                    disp.print("SOS");
                    break;
                case MSG_BEACON:
                    disp.setTextColor(TFT_BLUE);
                    disp.print("BCN");
                    break;
                case MSG_TEXT:
                    disp.setTextColor(TFT_WHITE);
                    disp.print("TXT");
                    break;
                case MSG_ACK:
                    disp.setTextColor(TFT_GREEN);
                    disp.print("ACK");
                    break;
                default:
                    disp.setTextColor(TFT_DARKGREY);
                    disp.print("???");
                    break;
            }

            // Device ID (short)
            disp.setCursor(35, y);
            disp.setTextColor(TFT_DARKGREY);
            disp.printf("%04X", msg.deviceId & 0xFFFF);

            // Text content
            disp.setCursor(70, y);
            disp.setTextColor(TFT_WHITE);
            if (msg.text[0]) {
                // Truncate to fit
                char truncated[30];
                strncpy(truncated, msg.text, 29);
                truncated[29] = 0;
                disp.print(truncated);
            } else if (msg.type == MSG_SOS || msg.type == MSG_BEACON) {
                disp.printf("%.4f,%.4f", msg.lat, msg.lon);
            }

            // RSSI for received messages
            if (msg.incoming) {
                disp.setCursor(210, y);
                disp.setTextColor(TFT_DARKGREY);
                disp.printf("%d", msg.rssi);
            }

            y += 12;
        }
    }

    // Bottom hint
    int hintY = DISPLAY_HEIGHT - 10;
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(2, hintY);
    disp.print("[ENTER]: type message");
}
