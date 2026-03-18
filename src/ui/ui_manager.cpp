#include "ui_manager.h"
#include "../i18n/strings.h"
#include "../lora/lora_protocol.h"

static void settingAdjust(AppSettings* s, int item, int dir);

void UiManager::begin(DisplayManager* disp, GpsManager* gps, LoRaManager* lora,
                       SosManager* sos, AppSettings* settings, StorageManager* storage) {
    _disp = disp;
    _gps = gps;
    _lora = lora;
    _sos = sos;
    _settings = settings;
    _storage = storage;
    _currentScreen = SCREEN_DASHBOARD;
    _lastInputMs = millis();
    Serial.println("[UI] Manager initialized");
}

void UiManager::update() {
    handleInput();

    // Screen timeout — actually turn off backlight to save battery
    if (_settings->screenTimeoutSec > 0 && !_screenOff) {
        if (millis() - _lastInputMs > (uint32_t)_settings->screenTimeoutSec * 1000) {
            _screenOff = true;
            M5Cardputer.Display.setBrightness(0); // backlight off
            return;
        }
    }
    if (_screenOff) return;

    _disp->clear();

    GpsData gpsData;
    _gps->getGpsData(gpsData);

    // Show SOS broadcasts in LoRa message list
    if (_sos->getState() == SOS_ACTIVE) {
        static uint32_t lastSosMsgMs = 0;
        if (millis() - lastSosMsgMs >= SOS_BROADCAST_INTERVAL_MS) {
            lastSosMsgMs = millis();
            LoRaMessage sosMsg = {};
            sosMsg.type = MSG_SOS;
            sosMsg.deviceId = _settings->deviceId;
            sosMsg.lat = gpsData.lat;
            sosMsg.lon = gpsData.lon;
            sosMsg.altitude = gpsData.altitude;
            sosMsg.battery = (uint8_t)M5.Power.getBatteryLevel();
            sosMsg.incoming = false;
            strncpy(sosMsg.text, "SOS", sizeof(sosMsg.text));
            addLoRaMessage(sosMsg);
        }
    }

    // Log to GPX when recording
    if (_recording && _storage && gpsData.hasFix) {
        static uint32_t lastLogMs = 0;
        uint32_t interval = (uint32_t)_settings->gpsTrackIntervalSec * 1000;
        if (millis() - lastLogMs >= interval) {
            lastLogMs = millis();
            _storage->logTrackPoint(gpsData.lat, gpsData.lon,
                                     gpsData.altitude, gpsData.utcTime);
        }
    }

    uint8_t battery = (uint8_t)M5.Power.getBatteryLevel();
    _disp->drawStatusBar(gpsData, battery, _lora->isInitialized(),
                          _sos->getState(), _currentScreen, _recording);

    drawCurrentScreen();

    // Waypoint selector overlay
    if (_waypointMode) {
        drawWaypointSelector(*_disp, _waypointSelected);
    }

    // Waypoint placed notification (small toast at top)
    if (_wpPlacedMs > 0 && millis() - _wpPlacedMs < 1200) {
        int toastW = 100;
        int toastX = (DISPLAY_WIDTH - toastW) / 2;
        int toastY = STATUS_BAR_HEIGHT + 2;
        _disp->fillRect(toastX, toastY, toastW, 12, TFT_GREEN);
        _disp->setTextSize(1);
        _disp->setTextColor(TFT_BLACK, TFT_GREEN);
        const char* msg = tr(STR_WAYPOINT_PLACED);
        int tw = (int)strlen(msg) * 6;
        _disp->setCursor(toastX + (toastW - tw) / 2, toastY + 2);
        _disp->print(msg);
    } else {
        _wpPlacedMs = 0;
    }

    // Recording started toast
    if (_recToastMs > 0 && millis() - _recToastMs < 2000) {
        int toastW = _recToastSdFail ? 180 : 140;
        int toastX = (DISPLAY_WIDTH - toastW) / 2;
        int toastY = STATUS_BAR_HEIGHT + 2;
        uint16_t bg = _recToastSdFail ? TFT_RED : TFT_GREEN;
        _disp->fillRect(toastX, toastY, toastW, 12, bg);
        _disp->setTextSize(1);
        _disp->setTextColor(TFT_BLACK, bg);
        _disp->setCursor(toastX + 4, toastY + 2);
        if (_recToastSdFail) {
            _disp->print("REC: no SD! memory only");
        } else {
            _disp->print("REC: saving to SD");
        }
    } else {
        _recToastMs = 0;
    }

    // Space long-press progress bar for recording toggle
    if (_spaceHeld) {
        uint32_t elapsed = millis() - _spacePressStart;
        float progress = (float)elapsed / 2000.0f;
        if (progress > 1.0f) progress = 1.0f;

        int barY = DISPLAY_HEIGHT - 16;
        int barH = 14;
        int barW = DISPLAY_WIDTH - 20;
        int barX = 10;

        // Background
        _disp->fillRect(barX - 2, barY - 2, barW + 4, barH + 4, TFT_BLACK);
        _disp->drawRect(barX - 2, barY - 2, barW + 4, barH + 4, TFT_DARKGREY);

        // Progress fill
        uint16_t barColor = _recording ? TFT_RED : TFT_GREEN;
        int fillW = (int)(barW * progress);
        _disp->fillRect(barX, barY, fillW, barH, barColor);

        // Label
        _disp->setTextSize(1);
        _disp->setTextColor(TFT_WHITE, TFT_BLACK);
        _disp->setCursor(barX + 4, barY + 3);
        _disp->print(_recording ? tr(STR_STOPPING_REC) : tr(STR_STARTING_REC));
    }

    // SOS activate progress bar (Fn+S)
    if (_fnSHeld && _sos->getState() == SOS_IDLE) {
        uint32_t elapsed = millis() - _fnSPressStart;
        float progress = (float)elapsed / (float)SOS_ACTIVATE_HOLD_MS;
        if (progress > 1.0f) progress = 1.0f;

        int barY = DISPLAY_HEIGHT - 16;
        int barW = DISPLAY_WIDTH - 20;
        int barX = 10;

        _disp->fillRect(barX - 2, barY - 2, barW + 4, 18, TFT_BLACK);
        _disp->drawRect(barX - 2, barY - 2, barW + 4, 18, TFT_RED);
        _disp->fillRect(barX, barY, (int)(barW * progress), 14, TFT_RED);

        _disp->setTextSize(1);
        _disp->setTextColor(TFT_WHITE, TFT_BLACK);
        _disp->setCursor(barX + 4, barY + 3);
        _disp->print(tr(STR_ACTIVATING_SOS));
    }

    // SOS cancel progress bar (Fn+C)
    if (_fnCHeld && (_sos->getState() == SOS_ACTIVE || _sos->getState() == SOS_COUNTDOWN)) {
        uint32_t elapsed = millis() - _fnCPressStart;
        float progress = (float)elapsed / (float)SOS_CANCEL_HOLD_MS;
        if (progress > 1.0f) progress = 1.0f;

        int barY = DISPLAY_HEIGHT - 16;
        int barW = DISPLAY_WIDTH - 20;
        int barX = 10;

        _disp->fillRect(barX - 2, barY - 2, barW + 4, 18, TFT_BLACK);
        _disp->drawRect(barX - 2, barY - 2, barW + 4, 18, TFT_GREEN);
        _disp->fillRect(barX, barY, (int)(barW * progress), 14, TFT_GREEN);

        _disp->setTextSize(1);
        _disp->setTextColor(TFT_BLACK, TFT_GREEN);
        _disp->setCursor(barX + 4, barY + 3);
        _disp->print(tr(STR_CANCELLING_SOS));
    }

    _disp->pushSprite();
}

void UiManager::handleLongPresses() {
    Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

    // G0 button (BtnA on back of device) for SOS toggle
    // Hold 2s to activate SOS, press again to cancel
    bool g0Down = M5.BtnA.isPressed();
    if (g0Down) {
        if (!_fnSHeld) {
            _fnSPressStart = millis();
            _fnSHeld = true;
        } else if (millis() - _fnSPressStart >= SOS_ACTIVATE_HOLD_MS) {
            if (_sos->getState() == SOS_IDLE) {
                _sos->onActivatePressed();
                _currentScreen = SCREEN_SOS;
            } else if (_sos->getState() == SOS_ACTIVE || _sos->getState() == SOS_COUNTDOWN) {
                _sos->onCancelPressed();
            }
            _fnSHeld = false;
        }
    } else {
        _fnSHeld = false;
    }

    // Space for recording toggle (3 second hold)
    bool spaceDown = M5Cardputer.Keyboard.isKeyPressed(' ');
    if (spaceDown) {
        if (!_spaceHeld) {
            _spacePressStart = millis();
            _spaceHeld = true;
        } else if (millis() - _spacePressStart >= 2000) {
            // Toggle recording
            if (!_recording) {
                _recording = true;
                _recordStartMs = millis();
                if (_storage) {
                    GpsData gd;
                    _gps->getGpsData(gd);
                    char filename[32];
                    if (gd.utcDate[0] != '0') {
                        snprintf(filename, sizeof(filename), "%s.gpx", gd.utcDate);
                    } else {
                        snprintf(filename, sizeof(filename), "track_%lu.gpx", millis() / 1000);
                    }
                    _recToastSdFail = !_storage->beginTrackLog(filename);
                    if (_recToastSdFail) {
                        Serial.println("[UI] SD write failed — memory-only recording");
                    }
                } else {
                    _recToastSdFail = true;
                }
                _recToastMs = millis();
                Serial.println("[UI] Track recording STARTED");
            } else {
                _recording = false;
                if (_storage) {
                    _storage->endTrackLog();
                }
                Serial.println("[UI] Track recording STOPPED");
            }
            _spaceHeld = false; // reset to prevent re-trigger
        }
    } else {
        _spaceHeld = false;
    }

    // Settings 'i' key held state (disabled during name editing)
    if (_currentScreen == SCREEN_SETTINGS && !_inputMode) {
        _settingsInfoHeld = M5Cardputer.Keyboard.isKeyPressed('i');
    } else {
        _settingsInfoHeld = false;
    }
}

void UiManager::handleInput() {
    M5Cardputer.update();

    // Long-press checks run every frame regardless of key change events
    handleLongPresses();

    if (!M5Cardputer.Keyboard.isChange()) return;

    // Any input wakes screen
    if (_screenOff) {
        _screenOff = false;
        _lastInputMs = millis();
        M5Cardputer.Display.setBrightness(128); // backlight on
        return;
    }
    _lastInputMs = millis();

    if (M5Cardputer.Keyboard.isPressed()) {
        Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

        for (auto key : status.word) {
            if (key == 0) continue;

            // Number keys 1-7 always switch screens (except in text input)
            if (!_inputMode && !_waypointMode && key >= '1' && key <= '0' + SCREEN_COUNT) {
                int screen = key - '1';
                if (screen < SCREEN_COUNT) {
                    _currentScreen = (Screen)screen;
                }
            } else if (_waypointMode) {
                handleWaypointInput(key);
            } else if (_currentScreen == SCREEN_SETTINGS) {
                handleSettingsInput(key);  // handles both normal and name-edit mode
            } else if (_inputMode) {
                handleLoRaInput(key);
            } else {
                handleNavigation(key);
            }
        }

        // Special keys (Enter, Tab, Backspace, ESC) are NOT in status.word
        // They must be checked via dedicated flags
        if (_waypointMode) {
            if (status.enter) {
                placeWaypoint((WaypointType)_waypointSelected);
                _waypointMode = false;
            } else if (status.del) {
                _waypointMode = false;
            }
        } else if (_currentScreen == SCREEN_SETTINGS) {
            // Settings: handle name editing and normal Enter
            if (_inputMode) {
                if (status.enter) {
                    // Save edited name
                    strncpy(_settings->deviceName, _inputBuffer, sizeof(_settings->deviceName) - 1);
                    _settings->deviceName[sizeof(_settings->deviceName) - 1] = '\0';
                    if (_storage) _storage->saveSettings(*_settings);
                    _inputMode = false;
                } else if (status.del) {
                    if (_inputLen > 0) _inputBuffer[--_inputLen] = 0;
                }
            } else if (status.enter) {
                if (_settingsSelected == 0) {
                    _inputMode = true;
                    _inputLen = strlen(_settings->deviceName);
                    strncpy(_inputBuffer, _settings->deviceName, MAX_TEXT_LENGTH);
                } else {
                    settingAdjust(_settings, _settingsSelected, +1);
                    if (_storage) _storage->saveSettings(*_settings);
                }
            }
        } else if (_inputMode) {
            // LoRa text input
            if (status.enter) {
                handleLoRaInput('\n');
            } else if (status.del) {
                handleLoRaInput('\b');
            }
        } else {
            if (status.enter && _currentScreen == SCREEN_LORA) {
                _inputMode = true;
                _inputLen = 0;
                memset(_inputBuffer, 0, sizeof(_inputBuffer));
            }
        }

        // Tab key cycles through screens (not in overlay modes)
        if (status.tab && !_waypointMode && !_inputMode) {
            _currentScreen = (Screen)((_currentScreen + 1) % SCREEN_COUNT);
        }
    }
}

void UiManager::handleNavigation(char key) {
    // Number keys 1-7 switch screens directly
    if (key >= '1' && key <= '0' + SCREEN_COUNT) {
        int screen = key - '1';
        if (screen < SCREEN_COUNT) {
            _currentScreen = (Screen)screen;
        }
    }

    // Enter key on LoRa screen starts text input
    if (key == '\n' && _currentScreen == SCREEN_LORA) {
        _inputMode = true;
        _inputLen = 0;
        memset(_inputBuffer, 0, sizeof(_inputBuffer));
    }

    // Track screen sub-tabs: A=Active, S=hiStory, D=Details
    if (_currentScreen == SCREEN_MAP) {
        if (key == 'a' || key == 'A') { _trackTab = 0; _backtrackMode = false; }
        else if (key == 's' || key == 'S') { _trackTab = 1; _backtrackMode = false; }
        else if (key == 'd' || key == 'D') { _trackTab = 2; _backtrackMode = false; }
        else if (key == 'b' || key == 'B') {
            if (_trackTab == 0) _backtrackMode = !_backtrackMode;
        }
        // History tab navigation
        if (_trackTab == 1) {
            if (key == ';') { if (_historySelected > 0) _historySelected--; }
            else if (key == '.') { _historySelected++; } // clamped in draw
        }
    }

    // M key opens waypoint marker selector
    if (key == 'm' || key == 'M') {
        _waypointMode = true;
        _waypointSelected = 0;
    }

    // World map controls
    if (_currentScreen == SCREEN_WORLDMAP) {
        if (_mapInfoPopup) {
            // Inside info popup: toggle layers
            if (key == 'b' || key == 'B') { _mapLayers.borders = !_mapLayers.borders; _mapDirty = true; }
            else if (key == 's' || key == 'S') { _mapLayers.states = !_mapLayers.states; _mapDirty = true; }
            else if (key == 'r' || key == 'R') { _mapLayers.rivers = !_mapLayers.rivers; _mapDirty = true; }
            else if (key == 'l' || key == 'L') { _mapLayers.lakes = !_mapLayers.lakes; _mapDirty = true; }
            else if (key == 'u' || key == 'U') { _mapLayers.urban = !_mapLayers.urban; _mapDirty = true; }
            else if (key == 't' || key == 'T') { _mapLayers.contours = !_mapLayers.contours; _mapDirty = true; }
            else if (key == 'c' || key == 'C') { _mapLayers.cities = !_mapLayers.cities; _mapDirty = true; }
            else if (key == 'i' || key == 'I') _mapInfoPopup = false;
        } else {
            // Normal map mode
            if (key == 'z' || key == 'Z') {
                if (_mapZoom < 15) { _mapZoom++; _mapDirty = true; }
            } else if (key == 'x' || key == 'X') {
                if (_mapZoom > 0) { _mapZoom--; _mapDirty = true; }
            } else if (key == 'i' || key == 'I') {
                _mapInfoPopup = true;
            }
        }
    }

    // Space bar recording is handled by long-press in handleLongPresses()
}

void UiManager::handleSosInput() {} // merged into handleLongPresses()

void UiManager::handleLoRaInput(char key) {
    if (key == '\n') {
        // Send the message
        if (_inputLen > 0 && _lora->isInitialized()) {
            GpsData gpsData;
            _gps->getGpsData(gpsData);

            LoRaMessage msg = {};
            msg.type = MSG_TEXT;
            msg.deviceId = _settings->deviceId;
            msg.lat = gpsData.lat;
            msg.lon = gpsData.lon;
            msg.altitude = gpsData.altitude;
            msg.battery = (uint8_t)M5.Power.getBatteryLevel();
            strncpy(msg.text, _inputBuffer, MAX_TEXT_LENGTH);
            msg.incoming = false;

            uint8_t buf[PROTOCOL_MAX_PACKET];
            size_t len = LoRaProtocol::encode(msg, buf, sizeof(buf));
            if (len > 0 && _lora->send(buf, len)) {
                addLoRaMessage(msg);
            }
        }
        _inputMode = false;
    } else if (key == '\b') {
        if (_inputLen > 0) {
            _inputBuffer[--_inputLen] = 0;
        }
    } else if (key == 27) { // ESC
        _inputMode = false;
    } else if (_inputLen < MAX_TEXT_LENGTH - 1) {
        _inputBuffer[_inputLen++] = key;
        _inputBuffer[_inputLen] = 0;
    }
}

// Settings items: 0=Name, 1=Lang, 2=Meshtastic, 3=Beacon, 4=SF, 5=ScreenOff, 6=GPSint, 7=Freq, 8=BW, 9=DevID
#undef SETTINGS_ITEM_COUNT
#define SETTINGS_ITEM_COUNT 10

static void settingAdjust(AppSettings* s, int item, int dir) {
    switch (item) {
        case 0: // Name — handled separately via text input
            break;
        case 1: // Language
            s->language = (s->language == LANG_EN) ? LANG_IT : LANG_EN;
            currentLanguage = s->language;
            break;
        case 2: // Meshtastic
            s->meshtasticMode = !s->meshtasticMode;
            break;
        case 3: // Beacon
            s->beaconEnabled = !s->beaconEnabled;
            break;
        case 4: // Spread Factor
            if (dir > 0 && s->loraSF < 12) s->loraSF++;
            if (dir < 0 && s->loraSF > 7) s->loraSF--;
            break;
        case 5: // Screen timeout
        {
            uint16_t vals[] = {0, 10, 30, 60, 120};
            int n = 5, idx = 0;
            for (int i = 0; i < n; i++)
                if (s->screenTimeoutSec == vals[i]) { idx = i; break; }
            idx = (idx + dir + n) % n;
            s->screenTimeoutSec = vals[idx];
            break;
        }
        case 6: // GPS interval
        {
            uint16_t vals[] = {5, 10, 30, 60, 120, 300};
            int n = 6, idx = 0;
            for (int i = 0; i < n; i++)
                if (s->gpsTrackIntervalSec == vals[i]) { idx = i; break; }
            idx = (idx + dir + n) % n;
            s->gpsTrackIntervalSec = vals[idx];
            break;
        }
        // 7=Freq, 8=BW, 9=DevID - read only
    }
}

void UiManager::handleSettingsInput(char key) {
    if (_inputMode && _currentScreen == SCREEN_SETTINGS) {
        // Name editing mode
        if (key == '\n' || key == '\b' || key == 27) {
            // Handled in special key section
            return;
        }
        if (_inputLen < 11) {
            _inputBuffer[_inputLen++] = key;
            _inputBuffer[_inputLen] = 0;
        }
        return;
    }

    if (key == ';') { // up
        if (_settingsSelected > 0) _settingsSelected--;
    } else if (key == '.') { // down
        if (_settingsSelected < SETTINGS_ITEM_COUNT - 1) _settingsSelected++;
    } else if (key == '/') { // right arrow
        settingAdjust(_settings, _settingsSelected, +1);
        if (_storage) _storage->saveSettings(*_settings);
    } else if (key == ',') { // left arrow
        settingAdjust(_settings, _settingsSelected, -1);
        if (_storage) _storage->saveSettings(*_settings);
    }
}

void UiManager::handleWaypointInput(char key) {
    // 4x3 grid navigation
    int col = _waypointSelected % 4;
    int row = _waypointSelected / 4;

    if (key == ';') { // up
        if (row > 0) _waypointSelected -= 4;
    } else if (key == '.') { // down
        if (row < 2) _waypointSelected += 4;
    } else if (key == ',') { // left
        if (col > 0) _waypointSelected--;
    } else if (key == '/') { // right
        if (col < 3) _waypointSelected++;
    } else if (key == '\n') {
        // Place the waypoint
        placeWaypoint((WaypointType)_waypointSelected);
        _waypointMode = false;
    } else if (key == 27 || key == 'm' || key == 'M') { // ESC or M to cancel
        _waypointMode = false;
    }

    // Clamp
    if (_waypointSelected < 0) _waypointSelected = 0;
    if (_waypointSelected >= WP_TYPE_COUNT) _waypointSelected = WP_TYPE_COUNT - 1;
}

void UiManager::placeWaypoint(WaypointType type) {
    if (_waypointCount >= MAX_WAYPOINTS) {
        // Shift buffer, drop oldest
        memmove(&_waypoints[0], &_waypoints[1],
                sizeof(Waypoint) * (MAX_WAYPOINTS - 1));
        _waypointCount = MAX_WAYPOINTS - 1;
    }

    GpsData gpsData;
    _gps->getGpsData(gpsData);

    Waypoint& wp = _waypoints[_waypointCount++];
    wp.lat = gpsData.lat;
    wp.lon = gpsData.lon;
    wp.altitude = gpsData.altitude;
    wp.type = type;
    wp.timestamp = millis();

    _wpPlacedMs = millis();
    Serial.printf("[UI] Waypoint placed: type=%d at %.6f, %.6f\n",
                  type, wp.lat, wp.lon);
}

void UiManager::addLoRaMessage(const LoRaMessage& msg) {
    if (_messageCount < MAX_LORA_MESSAGES) {
        _messages[_messageCount++] = msg;
    } else {
        // Shift messages, drop oldest
        memmove(&_messages[0], &_messages[1],
                sizeof(LoRaMessage) * (MAX_LORA_MESSAGES - 1));
        _messages[MAX_LORA_MESSAGES - 1] = msg;
    }
}

void UiManager::drawCurrentScreen() {
    GpsData gpsData;
    _gps->getGpsData(gpsData);

    switch (_currentScreen) {
        case SCREEN_DASHBOARD:
            drawDashboard(*_disp, gpsData, _recording);
            break;
        case SCREEN_MAP:
            drawTrackScreen(*_disp, *_gps, _waypoints, _waypointCount,
                            _recording, _trackTab, _backtrackMode,
                            _storage, _historySelected, _historyCount);
            break;
        case SCREEN_ELEVATION:
            drawElevation(*_disp, *_gps, gpsData);
            break;
        case SCREEN_SATELLITES:
            drawSatellites(*_disp, gpsData);
            break;
        case SCREEN_LORA:
            drawLoRaScreen(*_disp, _messages, _messageCount,
                           _lora->isInitialized(), _lora->getLastRSSI());
            break;
        case SCREEN_SOS:
            drawSosScreen(*_disp, *_sos, gpsData);
            break;
        case SCREEN_WORLDMAP:
        {
            // Load nearby cities from SD when on world map (if GPS has fix)
            const MapCity* sdCities = nullptr;
            int sdCityCount = 0;
            if (_storage && _storage->isSdAvailable() && _mapLayers.cities) {
                GpsData gd;
                _gps->getGpsData(gd);
                if (gd.hasFix) {
                    float range = (_mapZoom <= 3) ? 10.0f : (_mapZoom <= 5) ? 3.0f : 1.5f;
                    _storage->loadNearbyCities((float)gd.lat, (float)gd.lon, range);
                }
                sdCities = _storage->getSdCities();
                sdCityCount = _storage->getSdCityCount();
            }
            drawWorldMap(*_disp, *_gps, _waypoints, _waypointCount, _mapZoom,
                         sdCities, sdCityCount, &_mapLayers, _storage, _mapDirty);
            _mapDirty = false;

            // Layer info popup overlay
            if (_mapInfoPopup) {
                int px = 15, py = _disp->contentY() + 4;
                int pw = 210, ph = 100;
                _disp->fillRect(px, py, pw, ph, TFT_BLACK);
                _disp->drawRect(px, py, pw, ph, TFT_CYAN);
                _disp->setTextSize(1);
                _disp->setTextColor(TFT_CYAN);
                _disp->setCursor(px + 4, py + 3);
                _disp->print("Map Layers (press to toggle)");

                auto drawToggle = [&](int row, char key, const char* name, bool on) {
                    int ry = py + 14 + row * 10;
                    _disp->setTextColor(TFT_YELLOW);
                    _disp->setCursor(px + 6, ry);
                    _disp->printf("%c", key);
                    _disp->setTextColor(on ? TFT_GREEN : TFT_RED);
                    _disp->setCursor(px + 18, ry);
                    _disp->printf("%-10s [%s]", name, on ? "ON" : "OFF");
                };

                drawToggle(0, 'B', "Borders", _mapLayers.borders);
                drawToggle(1, 'R', "Rivers", _mapLayers.rivers);
                drawToggle(2, 'S', "States", _mapLayers.states);
                drawToggle(3, 'L', "Lakes", _mapLayers.lakes);
                drawToggle(4, 'U', "Urban", _mapLayers.urban);
                drawToggle(5, 'T', "Contours", _mapLayers.contours);
                drawToggle(6, 'C', "Cities", _mapLayers.cities);

                _disp->setTextColor(TFT_DARKGREY);
                _disp->setCursor(px + 6, py + ph - 10);
                _disp->print("i = close");
            }
        }
            break;
        case SCREEN_SETTINGS:
            drawSettingsScreen(*_disp, *_settings, _settingsSelected, _settingsInfoHeld);
            break;
        case SCREEN_HELP:
            drawHelpScreen(*_disp);
            break;
        default:
            break;
    }

    // Draw input bar if in text input mode (LoRa messages or name editing)
    if (_inputMode && (_currentScreen == SCREEN_LORA || _currentScreen == SCREEN_SETTINGS)) {
        int y = DISPLAY_HEIGHT - 14;
        _disp->fillRect(0, y, DISPLAY_WIDTH, 14, TFT_NAVY);
        _disp->setCursor(2, y + 3);
        _disp->setTextColor(TFT_WHITE, TFT_NAVY);
        _disp->setTextSize(1);
        if (_currentScreen == SCREEN_SETTINGS)
            _disp->printf("Name: %s_", _inputBuffer);
        else
            _disp->printf("> %s_", _inputBuffer);
    }
}
