#pragma once

#include "../types.h"

// =============================================================================
// Bilingual String Table (EN / IT)
// =============================================================================

// String IDs
enum StringId : uint8_t {
    STR_DASHBOARD = 0,
    STR_MAP,
    STR_SATELLITES,
    STR_LORA,
    STR_SOS,
    STR_SETTINGS,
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
    STR_COUNT // must be last
};

// String table: [StringId][Language]
static const char* const STRING_TABLE[][2] = {
    // STR_DASHBOARD
    {"Dashboard",           "Dashboard"},
    // STR_MAP
    {"Map",                 "Mappa"},
    // STR_SATELLITES
    {"Satellites",          "Satelliti"},
    // STR_LORA
    {"LoRa",                "LoRa"},
    // STR_SOS
    {"SOS",                 "SOS"},
    // STR_SETTINGS
    {"Settings",            "Impostazioni"},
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
    {"Hold Fn+S for SOS",   "Tieni Fn+S per SOS"},
    // STR_SOS_COUNTDOWN
    {"SOS in %ds...",       "SOS tra %ds..."},
    // STR_SOS_ACTIVE
    {"!! SOS ACTIVE !!",    "!! SOS ATTIVO !!"},
    // STR_SOS_SENDING
    {"Sending SOS...",      "Invio SOS..."},
    // STR_SOS_HOLD_TO_CANCEL
    {"Hold Fn+C to cancel", "Tieni Fn+C per annullare"},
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
};

// Current language (global)
extern Language currentLanguage;

// Helper to get localized string
inline const char* tr(StringId id) {
    return STRING_TABLE[id][currentLanguage];
}
