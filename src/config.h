#pragma once

// =============================================================================
// Firmware Version
// =============================================================================
#define FW_VERSION        "v1.8.0"
#define FW_VERSION_MAJOR  1
#define FW_VERSION_MINOR  8
#define FW_VERSION_PATCH  0

// =============================================================================
// Pin Definitions - M5Stack Cardputer ADV + Cap LoRa-1262
// =============================================================================

// GPS (ATGM336H) - UART
#define GPS_RX_PIN        15
#define GPS_TX_PIN        13
#define GPS_BAUD_RATE     115200

// LoRa (SX1262) - SPI
#define LORA_NSS_PIN      5
#define LORA_MOSI_PIN     14
#define LORA_MISO_PIN     39
#define LORA_SCK_PIN      40
#define LORA_IRQ_PIN      4   // DIO1
#define LORA_RST_PIN      3
#define LORA_BUSY_PIN     6

// =============================================================================
// LoRa Configuration
// =============================================================================
#define LORA_FREQUENCY        868.0   // MHz (EU)
#define LORA_BANDWIDTH        125.0   // kHz
#define LORA_SF_NORMAL        7       // SF for normal messages
#define LORA_SF_SOS           12      // SF for SOS (max range)
#define LORA_CODING_RATE      5       // 4/5
#define LORA_SYNC_WORD        0x2B
#define LORA_TX_POWER         22      // dBm (max for SX1262)
#define LORA_PREAMBLE_LEN     8

// =============================================================================
// SOS Configuration
// =============================================================================
#define SOS_ACTIVATE_HOLD_MS  2000    // 2 seconds hold to activate
#define SOS_CANCEL_HOLD_MS    2000    // 2 seconds hold to cancel
#define SOS_COUNTDOWN_MS      5000    // 5 seconds countdown before first broadcast
#define SOS_BROADCAST_INTERVAL_MS 30000 // 30 seconds between broadcasts
#define SOS_FLASH_INTERVAL_MS 500     // Display flash interval

// =============================================================================
// GPS Configuration
// =============================================================================
#define GPS_TASK_STACK_SIZE   4096
#define GPS_TASK_PRIORITY     2
#define GPS_TASK_CORE         0       // Run GPS on Core 0
#define TRACK_BUFFER_SIZE     200     // Max breadcrumb points

// =============================================================================
// Display Configuration
// =============================================================================
#define DISPLAY_WIDTH         240
#define DISPLAY_HEIGHT        135
#define STATUS_BAR_HEIGHT     14
#define FONT_SMALL_HEIGHT     8
#define FONT_MEDIUM_HEIGHT    12

// =============================================================================
// Protocol
// =============================================================================
#define PROTOCOL_MAGIC        0xCA
#define PROTOCOL_VERSION      0x01

// Message types
#define MSG_SOS               0x01
#define MSG_BEACON            0x02
#define MSG_TEXT              0x03
#define MSG_ACK               0x04
#define MSG_SOS_CANCEL        0x05

// =============================================================================
// Misc
// =============================================================================
#define BEACON_INTERVAL_MS    60000   // 1 minute beacon interval
#define MAX_LORA_MESSAGES     20      // Message history buffer
#define MAX_TEXT_LENGTH       64
#define SETTINGS_NAMESPACE    "sos_fw"
