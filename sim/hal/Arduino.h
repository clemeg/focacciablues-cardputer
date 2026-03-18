#pragma once

// Arduino API mock for native simulator

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <thread>

#ifndef PI
#define PI 3.14159265358979323846
#endif

// Timing
static inline uint32_t millis() {
    static auto start = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();
}

static inline void delay(uint32_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// Serial mock
class SerialMock {
public:
    void begin(unsigned long) {}
    void println(const char* s) { printf("%s\n", s); }
    void print(const char* s) { printf("%s", s); }
    void printf(const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        vprintf(fmt, args);
        va_end(args);
    }
};

static SerialMock Serial;

// HardwareSerial mock
#define SERIAL_8N1 0x800001c

class HardwareSerial {
public:
    HardwareSerial(int) {}
    void begin(unsigned long, uint32_t = 0, int = -1, int = -1) {}
    int available() { return 0; }
    int read() { return -1; }
};

// PROGMEM / pgm_read stubs (no-op on native)
#define PROGMEM
#define pgm_read_word(addr) (*(const int16_t*)(addr))
#define pgm_read_byte(addr) (*(const uint8_t*)(addr))
#define memcpy_P(dest, src, n) memcpy(dest, src, n)
#define IRAM_ATTR

// GPIO stubs
#define INPUT 0x01
#define OUTPUT 0x02
#define INPUT_PULLUP 0x05
#define LOW 0
#define HIGH 1
static inline void pinMode(int, int) {}
static inline int digitalRead(int) { return 0; }
static inline void digitalWrite(int, int) {}
static inline int digitalPinToInterrupt(int pin) { return pin; }
static inline void attachInterrupt(int, void(*)(), int) {}

// Arduino min/max/constrain
using std::min;
using std::max;

template<typename T>
T constrain(T val, T lo, T hi) {
    return val < lo ? lo : (val > hi ? hi : val);
}

// FreeRTOS stubs
typedef void* SemaphoreHandle_t;
typedef void* TaskHandle_t;
typedef int BaseType_t;

#define pdTRUE 1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) (ms)
#define portMAX_DELAY 0xFFFFFFFF

static inline SemaphoreHandle_t xSemaphoreCreateMutex() { return (void*)1; }
static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t, uint32_t) { return pdTRUE; }
static inline void xSemaphoreGive(SemaphoreHandle_t) {}
static inline void vTaskDelay(uint32_t) {}

static inline BaseType_t xTaskCreatePinnedToCore(
    void (*fn)(void*), const char*, uint32_t, void* param,
    int, TaskHandle_t*, int) {
    // Don't actually launch a task - GPS sim data is fed differently
    (void)fn; (void)param;
    return pdTRUE;
}

// String class (minimal)
class String {
    char* _buf;
    size_t _len;
public:
    String() : _buf(nullptr), _len(0) {}
    String(const char* s) {
        _len = strlen(s);
        _buf = (char*)malloc(_len + 1);
        strcpy(_buf, s);
    }
    ~String() { free(_buf); }
    const char* c_str() const { return _buf ? _buf : ""; }
    size_t length() const { return _len; }
};

// File mock
#define FILE_WRITE 1
#define FILE_READ 0

class File {
public:
    operator bool() const { return false; }
    void println(const char*) {}
    void printf(const char*, ...) {}
    void flush() {}
    void close() {}
};
