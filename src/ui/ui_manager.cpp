#include "ui_manager.h"
#include "../i18n/strings.h"
#include "../lora/lora_protocol.h"

void UiManager::begin(DisplayManager* disp, GpsManager* gps, LoRaManager* lora,
                       SosManager* sos, AppSettings* settings) {
    _disp = disp;
    _gps = gps;
    _lora = lora;
    _sos = sos;
    _settings = settings;
    _currentScreen = SCREEN_DASHBOARD;
    Serial.println("[UI] Manager initialized");
}

void UiManager::update() {
    handleInput();
    _disp->clear();

    GpsData gpsData;
    _gps->getGpsData(gpsData);

    uint8_t battery = 100; // TODO: actual battery reading
    _disp->drawStatusBar(gpsData, battery, _lora->isInitialized(),
                          _sos->getState(), _currentScreen);

    drawCurrentScreen();
    _disp->pushSprite();
}

void UiManager::handleInput() {
    M5Cardputer.update();

    if (!M5Cardputer.Keyboard.isChange()) return;

    // SOS long-press handling
    handleSosInput();

    if (M5Cardputer.Keyboard.isPressed()) {
        Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

        for (auto key : status.word) {
            if (key == 0) continue;

            if (_inputMode) {
                handleLoRaInput(key);
            } else if (_currentScreen == SCREEN_SETTINGS) {
                handleSettingsInput(key);
            } else {
                handleNavigation(key);
            }
        }

        // Tab key cycles through screens
        if (status.tab) {
            _currentScreen = (Screen)((_currentScreen + 1) % SCREEN_COUNT);
        }

        // Backtick/Esc goes back to dashboard
        if (status.fn) {
            // Fn is held - check for special combos handled in handleSosInput
        }
    }
}

void UiManager::handleNavigation(char key) {
    // Number keys 1-6 switch screens directly
    if (key >= '1' && key <= '6') {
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
}

void UiManager::handleSosInput() {
    Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

    // Detect Fn+S long press for SOS activation
    bool fnS = status.fn && M5Cardputer.Keyboard.isKeyPressed('s');
    if (fnS) {
        if (!_fnSHeld) {
            _fnSPressStart = millis();
            _fnSHeld = true;
        } else if (millis() - _fnSPressStart >= SOS_ACTIVATE_HOLD_MS) {
            _sos->onActivatePressed();
            _fnSHeld = false;
            _currentScreen = SCREEN_SOS;
        }
    } else {
        _fnSHeld = false;
    }

    // Detect Fn+C long press for SOS cancellation
    bool fnC = status.fn && M5Cardputer.Keyboard.isKeyPressed('c');
    if (fnC) {
        if (!_fnCHeld) {
            _fnCPressStart = millis();
            _fnCHeld = true;
        } else if (millis() - _fnCPressStart >= SOS_CANCEL_HOLD_MS) {
            _sos->onCancelPressed();
            _fnCHeld = false;
        }
    } else {
        _fnCHeld = false;
    }
}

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
            msg.battery = 100;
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

void UiManager::handleSettingsInput(char key) {
    // Up/Down to navigate settings items
    if (key == ';') { // up (use ; as up arrow)
        if (_settingsSelected > 0) _settingsSelected--;
    } else if (key == '.') { // down (use . as down arrow)
        _settingsSelected++;
        if (_settingsSelected > 7) _settingsSelected = 7;
    } else if (key == '\n') {
        // Toggle/modify selected setting
        switch (_settingsSelected) {
            case 0: // Language
                _settings->language = (_settings->language == LANG_EN) ? LANG_IT : LANG_EN;
                currentLanguage = _settings->language;
                break;
            case 1: // Meshtastic mode
                _settings->meshtasticMode = !_settings->meshtasticMode;
                break;
            case 2: // Beacon
                _settings->beaconEnabled = !_settings->beaconEnabled;
                break;
            case 3: // SF+
                if (_settings->loraSF < 12) _settings->loraSF++;
                break;
            case 4: // SF-
                if (_settings->loraSF > 7) _settings->loraSF--;
                break;
        }
    }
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
            drawDashboard(*_disp, gpsData);
            break;
        case SCREEN_MAP:
            drawMap(*_disp, *_gps);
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
        case SCREEN_SETTINGS:
            drawSettingsScreen(*_disp, *_settings, _settingsSelected);
            break;
        default:
            break;
    }

    // Draw input bar if in text input mode
    if (_inputMode && _currentScreen == SCREEN_LORA) {
        int y = DISPLAY_HEIGHT - 14;
        _disp->fillRect(0, y, DISPLAY_WIDTH, 14, TFT_NAVY);
        _disp->setCursor(2, y + 3);
        _disp->setTextColor(TFT_WHITE, TFT_NAVY);
        _disp->setTextSize(1);
        _disp->printf("> %s_", _inputBuffer);
    }
}
