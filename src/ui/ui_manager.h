#pragma once

#include "../types.h"
#include "../display/display_manager.h"
#include "../gps/gps_manager.h"
#include "../lora/lora_manager.h"
#include "../sos/sos_manager.h"
#include "../storage/storage_manager.h"
#include <M5Cardputer.h>

// Forward declare screen draw functions
void drawDashboard(DisplayManager& disp, const GpsData& gps, bool recording);
void drawMap(DisplayManager& disp, GpsManager& gps, const Waypoint* waypoints, int wpCount);
class StorageManager;
void drawTrackScreen(DisplayManager& disp, GpsManager& gps,
                     const Waypoint* waypoints, int wpCount,
                     bool recording, int activeTab, bool backtrack,
                     StorageManager* storage, int& histSel, int& histCnt);
void drawWorldMap(DisplayManager& disp, GpsManager& gps, const Waypoint* waypoints, int wpCount, int zoomLevel,
                  const MapCity* sdCities = nullptr, int sdCityCount = 0,
                  const MapLayers* layers = nullptr, StorageManager* storage = nullptr,
                  bool sdDirty = true);
void drawElevation(DisplayManager& disp, GpsManager& gps, const GpsData& gps_data);
void drawSatellites(DisplayManager& disp, const GpsData& gps);
void drawLoRaScreen(DisplayManager& disp, LoRaMessage* messages, int msgCount,
                     bool loraOk, int16_t lastRSSI);
void drawSosScreen(DisplayManager& disp, SosManager& sos, const GpsData& gps);
void drawSettingsScreen(DisplayManager& disp, AppSettings& settings, int selectedItem, bool showInfo);
void drawHelpScreen(DisplayManager& disp);
void drawWaypointSelector(DisplayManager& disp, int selectedIndex);

class UiManager {
public:
    void begin(DisplayManager* disp, GpsManager* gps, LoRaManager* lora,
               SosManager* sos, AppSettings* settings, StorageManager* storage);
    void update(); // call every loop iteration

    Screen getCurrentScreen() { return _currentScreen; }

    // LoRa message buffer
    void addLoRaMessage(const LoRaMessage& msg);

    // Waypoints
    const Waypoint* getWaypoints() const { return _waypoints; }
    int getWaypointCount() const { return _waypointCount; }

private:
    DisplayManager* _disp = nullptr;
    GpsManager* _gps = nullptr;
    LoRaManager* _lora = nullptr;
    SosManager* _sos = nullptr;
    AppSettings* _settings = nullptr;
    StorageManager* _storage = nullptr;

    Screen _currentScreen = SCREEN_DASHBOARD;
    bool _recording = false;        // track recording active
    int _mapZoom = 3;               // Map zoom level (0-15)
    int _trackTab = 0;              // Track screen tab: 0=Active, 1=History, 2=Stats
    bool _backtrackMode = false;     // Backtrack navigation active
    int _historySelected = 0;        // Selected file in history list
    int _historyCount = 0;           // Number of GPX files found
    int _mapZoomPrev = -1;           // Previous zoom (for dirty detection)
    MapLayers _mapLayers;            // Layer visibility toggles
    MapLayers _mapLayersPrev;        // Previous layers (for dirty detection)
    bool _mapInfoPopup = false;      // "i" info popup on world map
    bool _mapDirty = true;           // True = re-render SD layers
    uint32_t _recordStartMs = 0;    // when recording started
    int _settingsSelected = 0;

    LoRaMessage _messages[MAX_LORA_MESSAGES];
    int _messageCount = 0;

    // Waypoints
    Waypoint _waypoints[MAX_WAYPOINTS];
    int _waypointCount = 0;
    bool _waypointMode = false;   // waypoint selector overlay active
    int _waypointSelected = 0;    // selected POI in 4x3 grid

    // Input state for long-press detection
    uint32_t _fnSPressStart = 0;
    uint32_t _fnCPressStart = 0;
    bool _fnSHeld = false;
    bool _fnCHeld = false;

    // Text input for LoRa messages
    char _inputBuffer[MAX_TEXT_LENGTH] = {0};
    int _inputLen = 0;
    bool _inputMode = false;

    // Screen timeout
    uint32_t _lastInputMs = 0;
    bool _screenOff = false;

    // Waypoint placed notification
    uint32_t _wpPlacedMs = 0;

    // Recording toast notification
    uint32_t _recToastMs = 0;
    bool _recToastSdFail = false;

    // Settings info overlay (held while 'i' pressed)
    bool _settingsInfoHeld = false;

    // Space long-press for recording toggle
    uint32_t _spacePressStart = 0;
    bool _spaceHeld = false;

    void handleInput();
    void handleLongPresses(); // SOS + space, checked every frame
    void handleNavigation(char key);
    void handleSosInput();
    void handleLoRaInput(char key);
    void handleSettingsInput(char key);
    void handleWaypointInput(char key);
    void placeWaypoint(WaypointType type);
    void drawCurrentScreen();
};
