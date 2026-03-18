#pragma once

#include "../types.h"

// =============================================================================
// Bilingual String Table (EN / IT)
// =============================================================================

// String IDs
enum StringId : uint8_t {
    STR_DASHBOARD = 0,
    STR_MAP,
    STR_ELEVATION,
    STR_SATELLITES,
    STR_LORA,
    STR_SOS,
    STR_SETTINGS,
    STR_HELP,
    STR_NO_FIX,
    STR_FIX_OK,
    STR_LAT,
    STR_LON,
    STR_ALT,
    STR_SPEED,
    STR_HEADING,
    STR_SATS,
    STR_HDOP,
    STR_TIME_UTC,
    STR_DISTANCE,
    STR_SOS_HOLD_TO_ACTIVATE,
    STR_SOS_COUNTDOWN,
    STR_SOS_ACTIVE,
    STR_SOS_SENDING,
    STR_SOS_HOLD_TO_CANCEL,
    STR_SOS_CANCELLED,
    STR_SOS_ACK_RECEIVED,
    STR_LORA_MESSAGES,
    STR_LORA_NO_MESSAGES,
    STR_LORA_SEND,
    STR_LORA_RSSI,
    STR_LANGUAGE,
    STR_FREQUENCY,
    STR_SPREAD_FACTOR,
    STR_BANDWIDTH,
    STR_MESHTASTIC,
    STR_BEACON,
    STR_BEACON_INTERVAL,
    STR_SAVE,
    STR_BACK,
    STR_ON,
    STR_OFF,
    STR_BATTERY,
    STR_LAST_FIX,
    STR_AGO,
    STR_NORTH,
    STR_SCALE,
    STR_SNR,
    STR_SCREEN_TIMEOUT,
    STR_GPS_INTERVAL,
    STR_NEVER,
    STR_WAYPOINT_PLACE,
    STR_WAYPOINT_PLACED,
    STR_WP_WATER,
    STR_WP_RIVER,
    STR_WP_GATE,
    STR_WP_CAMP,
    STR_WP_PARKING,
    STR_WP_JUNCTION,
    STR_WP_DANGER,
    STR_WP_SHELTER,
    STR_WP_VIEWPOINT,
    STR_WP_RUINS,
    STR_WP_BRIDGE,
    STR_WP_FOOD,
    STR_EXCELLENT,
    STR_GOOD,
    STR_MODERATE,
    STR_POOR,
    STR_GUIDE,
    STR_CYCLE_SCREENS,
    STR_HOLD_3S_SOS,
    STR_HOLD_3S_CANCEL,
    STR_PLACE_WP,
    STR_SEND_LORA_MSG,
    STR_WORLDMAP,
    STR_ZOOM_INOUT,
    STR_REC_HOLD_SPACE,
    STR_ACTIVATING_SOS,
    STR_CANCELLING_SOS,
    STR_STARTING_REC,
    STR_STOPPING_REC,
    STR_COUNT // must be last
};

// String table: [StringId][Language]
static const char* const STRING_TABLE[][2] = {
    // STR_DASHBOARD
    {"Dashboard",           "Dashboard"},
    // STR_MAP
    {"Map",                 "Mappa"},
    // STR_ELEVATION
    {"Elevation",           "Altimetria"},
    // STR_SATELLITES
    {"Satellites",          "Satelliti"},
    // STR_LORA
    {"LoRa",                "LoRa"},
    // STR_SOS
    {"SOS",                 "SOS"},
    // STR_SETTINGS
    {"Settings",            "Impostazioni"},
    // STR_HELP
    {"Help",                "Guida"},
    // STR_NO_FIX
    {"No GPS Fix",          "Nessun Fix GPS"},
    // STR_FIX_OK
    {"GPS Fix OK",          "Fix GPS OK"},
    // STR_LAT
    {"Lat",                 "Lat"},
    // STR_LON
    {"Lon",                 "Lon"},
    // STR_ALT
    {"Alt",                 "Alt"},
    // STR_SPEED
    {"Speed",               "Velocita'"},
    // STR_HEADING
    {"Heading",             "Direzione"},
    // STR_SATS
    {"Sats",                "Sat"},
    // STR_HDOP
    {"HDOP",                "HDOP"},
    // STR_TIME_UTC
    {"UTC",                 "UTC"},
    // STR_DISTANCE
    {"Distance",            "Distanza"},
    // STR_SOS_HOLD_TO_ACTIVATE
    {"Hold G0 button for SOS", "Tieni G0 per SOS"},
    // STR_SOS_COUNTDOWN
    {"SOS in %ds...",       "SOS tra %ds..."},
    // STR_SOS_ACTIVE
    {"!! SOS ACTIVE !!",    "!! SOS ATTIVO !!"},
    // STR_SOS_SENDING
    {"Sending SOS...",      "Invio SOS..."},
    // STR_SOS_HOLD_TO_CANCEL
    {"Hold G0 to cancel",   "Tieni G0 per annullare"},
    // STR_SOS_CANCELLED
    {"SOS Cancelled",       "SOS Annullato"},
    // STR_SOS_ACK_RECEIVED
    {"ACK Received!",       "ACK Ricevuto!"},
    // STR_LORA_MESSAGES
    {"Messages",            "Messaggi"},
    // STR_LORA_NO_MESSAGES
    {"No messages",         "Nessun messaggio"},
    // STR_LORA_SEND
    {"Send",                "Invia"},
    // STR_LORA_RSSI
    {"RSSI",                "RSSI"},
    // STR_LANGUAGE
    {"Language",            "Lingua"},
    // STR_FREQUENCY
    {"Frequency",           "Frequenza"},
    // STR_SPREAD_FACTOR
    {"Spread Factor",       "Spread Factor"},
    // STR_BANDWIDTH
    {"Bandwidth",           "Larghezza Banda"},
    // STR_MESHTASTIC
    {"Meshtastic Mode",     "Modo Meshtastic"},
    // STR_BEACON
    {"Beacon",              "Beacon"},
    // STR_BEACON_INTERVAL
    {"Beacon Interval",     "Intervallo Beacon"},
    // STR_SAVE
    {"Save",                "Salva"},
    // STR_BACK
    {"Back",                "Indietro"},
    // STR_ON
    {"ON",                  "ON"},
    // STR_OFF
    {"OFF",                 "OFF"},
    // STR_BATTERY
    {"Batt",                "Batt"},
    // STR_LAST_FIX
    {"Last fix",            "Ultimo fix"},
    // STR_AGO
    {"ago",                 "fa"},
    // STR_NORTH
    {"N",                   "N"},
    // STR_SCALE
    {"Scale",               "Scala"},
    // STR_SNR
    {"SNR",                 "SNR"},
    // STR_SCREEN_TIMEOUT
    {"Screen Off",          "Spegni Schermo"},
    // STR_GPS_INTERVAL
    {"GPS Interval",        "Intervallo GPS"},
    // STR_NEVER
    {"Never",               "Mai"},
    // STR_WAYPOINT_PLACE
    {"Place Marker",        "Segna Punto"},
    // STR_WAYPOINT_PLACED
    {"Marker placed!",      "Punto segnato!"},
    // STR_WP_WATER
    {"Water",               "Acqua"},
    // STR_WP_RIVER
    {"River",               "Fiume"},
    // STR_WP_GATE
    {"Gate",                "Cancello"},
    // STR_WP_CAMP
    {"Camp",                "Campo"},
    // STR_WP_PARKING
    {"Parking",             "Parch."},
    // STR_WP_JUNCTION
    {"Trail",               "Bivio"},
    // STR_WP_DANGER
    {"Danger",              "Pericolo"},
    // STR_WP_SHELTER
    {"Shelter",             "Rifugio"},
    // STR_WP_VIEWPOINT
    {"View",                "Vista"},
    // STR_WP_RUINS
    {"Ruins",               "Ruderi"},
    // STR_WP_BRIDGE
    {"Bridge",              "Ponte"},
    // STR_WP_FOOD
    {"Food",                "Ristoro"},
    // STR_EXCELLENT
    {"Excellent",           "Ottimo"},
    // STR_GOOD
    {"Good",                "Buono"},
    // STR_MODERATE
    {"Moderate",            "Discreto"},
    // STR_POOR
    {"Poor",                "Scarso"},
    // STR_GUIDE
    {"Quick Guide",         "Guida Rapida"},
    // STR_CYCLE_SCREENS
    {"Cycle screens",       "Cambia schermo"},
    // STR_HOLD_3S_SOS
    {"Hold 2s: send SOS",   "Tieni 2s: invia SOS"},
    // STR_HOLD_3S_CANCEL
    {"Hold 2s: cancel SOS", "Tieni 2s: annulla"},
    // STR_PLACE_WP
    {"Place waypoint",      "Segna punto"},
    // STR_SEND_LORA_MSG
    {"Send msg (screen 5)", "Invia msg (schermo 5)"},
    // STR_WORLDMAP
    {"World Map",           "Mappa Mondo"},
    // STR_ZOOM_INOUT
    {"z/x: zoom in/out",   "z/x: zoom +/-"},
    // STR_REC_HOLD_SPACE
    {"Hold SPACE: record",  "Tieni SPAZIO: registra"},
    // STR_ACTIVATING_SOS
    {"Activating SOS...",   "Attivazione SOS..."},
    // STR_CANCELLING_SOS
    {"Cancelling SOS...",   "Annullamento SOS..."},
    // STR_STARTING_REC
    {"Starting...",         "Avvio..."},
    // STR_STOPPING_REC
    {"Stopping...",         "Arresto..."},
};

// Current language (global)
extern Language currentLanguage;

// Helper to get localized string
inline const char* tr(StringId id) {
    return STRING_TABLE[id][currentLanguage];
}
