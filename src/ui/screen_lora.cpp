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

            // Sender name or ID
            disp.setCursor(35, y);
            disp.setTextColor(TFT_CYAN);
            if (msg.text[0] && (msg.type == MSG_BEACON || msg.type == MSG_SOS)) {
                // Beacon/SOS: text field contains device name
                char name[12];
                // For SOS, text is "SOS Name", extract name part
                const char* src = msg.text;
                if (msg.type == MSG_SOS && strncmp(src, "SOS ", 4) == 0) src += 4;
                strncpy(name, src, 11);
                name[11] = 0;
                disp.print(name);
            } else {
                disp.printf("%04X", msg.deviceId & 0xFFFF);
            }

            // Text content or coordinates
            disp.setCursor(95, y);
            disp.setTextColor(TFT_WHITE);
            if (msg.type == MSG_TEXT && msg.text[0]) {
                char trunc[24];
                strncpy(trunc, msg.text, 23);
                trunc[23] = 0;
                disp.print(trunc);
            } else if (msg.type == MSG_SOS) {
                disp.setTextColor(TFT_RED);
                disp.printf("%.4f,%.4f", msg.lat, msg.lon);
            } else if (msg.type == MSG_BEACON) {
                disp.setTextColor(TFT_DARKGREY);
                disp.printf("%.4f,%.4f", msg.lat, msg.lon);
            }

            // RSSI for received messages
            if (msg.incoming && msg.rssi != 0) {
                disp.setCursor(215, y);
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
