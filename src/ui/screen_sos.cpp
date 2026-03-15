#include "ui_manager.h"
#include "../i18n/strings.h"

void drawSosScreen(DisplayManager& disp, SosManager& sos, const GpsData& gps) {
    SosState state = sos.getState();

    switch (state) {
        case SOS_IDLE: {
            // Big centered text
            disp.drawCenteredText("SOS", disp.contentY() + 20, TFT_DARKGREY, 3);
            disp.drawCenteredText(tr(STR_SOS_HOLD_TO_ACTIVATE),
                                   disp.contentY() + 55, TFT_WHITE);

            // Show current position
            int y = disp.contentY() + 75;
            disp.setTextSize(1);
            disp.setTextColor(gps.hasFix ? TFT_GREEN : TFT_RED);
            disp.setCursor(2, y);
            if (gps.hasFix) {
                disp.printf("GPS: %.6f, %.6f  Alt: %.0fm", gps.lat, gps.lon, gps.altitude);
            } else {
                disp.printf("%s", tr(STR_NO_FIX));
                if (gps.lat != 0.0) {
                    y += 10;
                    disp.setTextColor(TFT_YELLOW);
                    disp.setCursor(2, y);
                    disp.printf("%s: %.6f, %.6f (%ds %s)",
                                tr(STR_LAST_FIX), gps.lat, gps.lon,
                                gps.fixAgeMs / 1000, tr(STR_AGO));
                }
            }
            break;
        }

        case SOS_COUNTDOWN: {
            int seconds = sos.getCountdownSeconds();
            bool flash = (millis() / 300) % 2 == 0;

            if (flash) {
                disp.fillRect(0, disp.contentY(), DISPLAY_WIDTH,
                               disp.contentHeight(), TFT_RED);
            }

            char countText[32];
            snprintf(countText, sizeof(countText), tr(STR_SOS_COUNTDOWN), seconds);
            disp.drawCenteredText(countText, disp.contentY() + 30,
                                   flash ? TFT_WHITE : TFT_RED, 2);

            disp.drawCenteredText(tr(STR_SOS_HOLD_TO_CANCEL),
                                   disp.contentY() + 70, TFT_WHITE);
            break;
        }

        case SOS_ACTIVE: {
            bool flash = (millis() / SOS_FLASH_INTERVAL_MS) % 2 == 0;

            if (flash) {
                disp.fillRect(0, disp.contentY(), DISPLAY_WIDTH,
                               disp.contentHeight(), TFT_RED);
            }

            disp.drawCenteredText(tr(STR_SOS_ACTIVE), disp.contentY() + 15,
                                   TFT_WHITE, 2);

            // Show coordinates being broadcast
            int y = disp.contentY() + 45;
            disp.setTextSize(1);
            disp.setTextColor(TFT_WHITE, flash ? TFT_RED : TFT_BLACK);
            disp.setCursor(2, y);
            disp.printf("%.6f, %.6f  Alt: %.0fm", gps.lat, gps.lon, gps.altitude);

            y += 12;
            disp.setCursor(2, y);
            uint32_t age = sos.getLastBroadcastAge();
            disp.printf("%s (%ds %s)", tr(STR_SOS_SENDING), age / 1000, tr(STR_AGO));

            // ACK status
            y += 14;
            if (sos.hasAck()) {
                disp.setTextColor(TFT_GREEN, flash ? TFT_RED : TFT_BLACK);
                disp.setCursor(2, y);
                disp.print(tr(STR_SOS_ACK_RECEIVED));
            }

            // Cancel hint
            y = DISPLAY_HEIGHT - 12;
            disp.setTextColor(TFT_YELLOW, flash ? TFT_RED : TFT_BLACK);
            disp.setCursor(2, y);
            disp.print(tr(STR_SOS_HOLD_TO_CANCEL));
            break;
        }

        case SOS_CANCELLED:
            disp.drawCenteredText(tr(STR_SOS_CANCELLED),
                                   disp.contentY() + 40, TFT_GREEN, 2);
            break;
    }
}
