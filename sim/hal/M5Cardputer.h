#pragma once

// Mock M5Cardputer for native SDL2 simulator

#include "Arduino.h"
#include <cstdint>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <vector>

// ============================================================================
// TFT Color Constants (RGB565)
// ============================================================================
#define TFT_BLACK       0x0000
#define TFT_WHITE       0xFFFF
#define TFT_RED         0xF800
#define TFT_GREEN       0x07E0
#define TFT_BLUE        0x001F
#define TFT_CYAN        0x07FF
#define TFT_YELLOW      0xFFE0
#define TFT_DARKGREY    0x7BEF
#define TFT_NAVY        0x000F
#define TFT_ORANGE      0xFD20
#define TFT_MAGENTA     0xF81F

// Text datum
#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define MC_DATUM 4
#define MR_DATUM 5

// ============================================================================
// Built-in 6x8 bitmap font (ASCII 32-126)
// ============================================================================
static const uint8_t font6x8[][6] = {
    {0x00,0x00,0x00,0x00,0x00,0x00}, // 32 space
    {0x00,0x00,0x5F,0x00,0x00,0x00}, // 33 !
    {0x00,0x07,0x00,0x07,0x00,0x00}, // 34 "
    {0x14,0x7F,0x14,0x7F,0x14,0x00}, // 35 #
    {0x24,0x2A,0x7F,0x2A,0x12,0x00}, // 36 $
    {0x23,0x13,0x08,0x64,0x62,0x00}, // 37 %
    {0x36,0x49,0x55,0x22,0x50,0x00}, // 38 &
    {0x00,0x05,0x03,0x00,0x00,0x00}, // 39 '
    {0x00,0x1C,0x22,0x41,0x00,0x00}, // 40 (
    {0x00,0x41,0x22,0x1C,0x00,0x00}, // 41 )
    {0x08,0x2A,0x1C,0x2A,0x08,0x00}, // 42 *
    {0x08,0x08,0x3E,0x08,0x08,0x00}, // 43 +
    {0x00,0x50,0x30,0x00,0x00,0x00}, // 44 ,
    {0x08,0x08,0x08,0x08,0x08,0x00}, // 45 -
    {0x00,0x60,0x60,0x00,0x00,0x00}, // 46 .
    {0x20,0x10,0x08,0x04,0x02,0x00}, // 47 /
    {0x3E,0x51,0x49,0x45,0x3E,0x00}, // 48 0
    {0x00,0x42,0x7F,0x40,0x00,0x00}, // 49 1
    {0x42,0x61,0x51,0x49,0x46,0x00}, // 50 2
    {0x21,0x41,0x45,0x4B,0x31,0x00}, // 51 3
    {0x18,0x14,0x12,0x7F,0x10,0x00}, // 52 4
    {0x27,0x45,0x45,0x45,0x39,0x00}, // 53 5
    {0x3C,0x4A,0x49,0x49,0x30,0x00}, // 54 6
    {0x01,0x71,0x09,0x05,0x03,0x00}, // 55 7
    {0x36,0x49,0x49,0x49,0x36,0x00}, // 56 8
    {0x06,0x49,0x49,0x29,0x1E,0x00}, // 57 9
    {0x00,0x36,0x36,0x00,0x00,0x00}, // 58 :
    {0x00,0x56,0x36,0x00,0x00,0x00}, // 59 ;
    {0x00,0x08,0x14,0x22,0x41,0x00}, // 60 <
    {0x14,0x14,0x14,0x14,0x14,0x00}, // 61 =
    {0x41,0x22,0x14,0x08,0x00,0x00}, // 62 >
    {0x02,0x01,0x51,0x09,0x06,0x00}, // 63 ?
    {0x32,0x49,0x79,0x41,0x3E,0x00}, // 64 @
    {0x7E,0x11,0x11,0x11,0x7E,0x00}, // 65 A
    {0x7F,0x49,0x49,0x49,0x36,0x00}, // 66 B
    {0x3E,0x41,0x41,0x41,0x22,0x00}, // 67 C
    {0x7F,0x41,0x41,0x22,0x1C,0x00}, // 68 D
    {0x7F,0x49,0x49,0x49,0x41,0x00}, // 69 E
    {0x7F,0x09,0x09,0x01,0x01,0x00}, // 70 F
    {0x3E,0x41,0x41,0x51,0x32,0x00}, // 71 G
    {0x7F,0x08,0x08,0x08,0x7F,0x00}, // 72 H
    {0x00,0x41,0x7F,0x41,0x00,0x00}, // 73 I
    {0x20,0x40,0x41,0x3F,0x01,0x00}, // 74 J
    {0x7F,0x08,0x14,0x22,0x41,0x00}, // 75 K
    {0x7F,0x40,0x40,0x40,0x40,0x00}, // 76 L
    {0x7F,0x02,0x04,0x02,0x7F,0x00}, // 77 M
    {0x7F,0x04,0x08,0x10,0x7F,0x00}, // 78 N
    {0x3E,0x41,0x41,0x41,0x3E,0x00}, // 79 O
    {0x7F,0x09,0x09,0x09,0x06,0x00}, // 80 P
    {0x3E,0x41,0x51,0x21,0x5E,0x00}, // 81 Q
    {0x7F,0x09,0x19,0x29,0x46,0x00}, // 82 R
    {0x46,0x49,0x49,0x49,0x31,0x00}, // 83 S
    {0x01,0x01,0x7F,0x01,0x01,0x00}, // 84 T
    {0x3F,0x40,0x40,0x40,0x3F,0x00}, // 85 U
    {0x1F,0x20,0x40,0x20,0x1F,0x00}, // 86 V
    {0x7F,0x20,0x18,0x20,0x7F,0x00}, // 87 W
    {0x63,0x14,0x08,0x14,0x63,0x00}, // 88 X
    {0x03,0x04,0x78,0x04,0x03,0x00}, // 89 Y
    {0x61,0x51,0x49,0x45,0x43,0x00}, // 90 Z
    {0x00,0x00,0x7F,0x41,0x41,0x00}, // 91 [
    {0x02,0x04,0x08,0x10,0x20,0x00}, // 92 backslash
    {0x41,0x41,0x7F,0x00,0x00,0x00}, // 93 ]
    {0x04,0x02,0x01,0x02,0x04,0x00}, // 94 ^
    {0x40,0x40,0x40,0x40,0x40,0x00}, // 95 _
    {0x00,0x01,0x02,0x04,0x00,0x00}, // 96 `
    {0x20,0x54,0x54,0x54,0x78,0x00}, // 97 a
    {0x7F,0x48,0x44,0x44,0x38,0x00}, // 98 b
    {0x38,0x44,0x44,0x44,0x20,0x00}, // 99 c
    {0x38,0x44,0x44,0x48,0x7F,0x00}, // 100 d
    {0x38,0x54,0x54,0x54,0x18,0x00}, // 101 e
    {0x08,0x7E,0x09,0x01,0x02,0x00}, // 102 f
    {0x08,0x14,0x54,0x54,0x3C,0x00}, // 103 g
    {0x7F,0x08,0x04,0x04,0x78,0x00}, // 104 h
    {0x00,0x44,0x7D,0x40,0x00,0x00}, // 105 i
    {0x20,0x40,0x44,0x3D,0x00,0x00}, // 106 j
    {0x00,0x7F,0x10,0x28,0x44,0x00}, // 107 k
    {0x00,0x41,0x7F,0x40,0x00,0x00}, // 108 l
    {0x7C,0x04,0x18,0x04,0x78,0x00}, // 109 m
    {0x7C,0x08,0x04,0x04,0x78,0x00}, // 110 n
    {0x38,0x44,0x44,0x44,0x38,0x00}, // 111 o
    {0x7C,0x14,0x14,0x14,0x08,0x00}, // 112 p
    {0x08,0x14,0x14,0x18,0x7C,0x00}, // 113 q
    {0x7C,0x08,0x04,0x04,0x08,0x00}, // 114 r
    {0x48,0x54,0x54,0x54,0x20,0x00}, // 115 s
    {0x04,0x3F,0x44,0x40,0x20,0x00}, // 116 t
    {0x3C,0x40,0x40,0x20,0x7C,0x00}, // 117 u
    {0x1C,0x20,0x40,0x20,0x1C,0x00}, // 118 v
    {0x3C,0x40,0x30,0x40,0x3C,0x00}, // 119 w
    {0x44,0x28,0x10,0x28,0x44,0x00}, // 120 x
    {0x0C,0x50,0x50,0x50,0x3C,0x00}, // 121 y
    {0x44,0x64,0x54,0x4C,0x44,0x00}, // 122 z
    {0x00,0x08,0x36,0x41,0x00,0x00}, // 123 {
    {0x00,0x00,0x7F,0x00,0x00,0x00}, // 124 |
    {0x00,0x41,0x36,0x08,0x00,0x00}, // 125 }
    {0x08,0x08,0x2A,0x1C,0x08,0x00}, // 126 ~
};

// ============================================================================
// SDL2 display backend (declared here, defined in sdl_backend.cpp)
// ============================================================================
namespace SimBackend {
    void init();
    void shutdown();
    void updateTexture(const uint16_t* framebuffer, int w, int h);
    void present();
    bool pollEvents(); // returns false if quit requested
    // Keyboard state
    bool keyboardChanged();
    bool anyKeyPressed();
    struct KeyState {
        std::vector<char> word;
        bool tab = false;
        bool fn = false;     // mapped to Left Ctrl
        bool enter = false;
        bool del = false;
    };
    KeyState getKeyState();
    bool isKeyPressed(char c);
    bool isRawKeyDown(int sdlKey); // Check raw SDL keycode
}

// ============================================================================
// M5Canvas - Sprite-based drawing surface backed by RGB565 framebuffer
// ============================================================================
class M5Display; // forward

class M5Canvas {
public:
    M5Canvas() {}
    M5Canvas(M5Display*) {} // ignore parent reference

    void createSprite(int w, int h) {
        _w = w; _h = h;
        delete[] _fb;
        _fb = new uint16_t[w * h];
        fillSprite(TFT_BLACK);
    }

    ~M5Canvas() { delete[] _fb; }

    void setTextWrap(bool) {}
    void setSwapBytes(bool) {}

    void fillSprite(uint16_t color) {
        for (int i = 0; i < _w * _h; i++) _fb[i] = color;
    }

    void pushSprite(int, int) {
        SimBackend::updateTexture(_fb, _w, _h);
        SimBackend::present();
    }

    // Push to another canvas (for sprite compositing)
    void pushSprite(M5Canvas* dst, int ox, int oy, uint16_t transColor = 0) {
        if (!dst || !dst->_fb || !_fb) return;
        for (int y = 0; y < _h; y++) {
            for (int x = 0; x < _w; x++) {
                uint16_t c = _fb[y * _w + x];
                if (c != transColor) {
                    int dx = ox + x, dy = oy + y;
                    if (dx >= 0 && dx < dst->_w && dy >= 0 && dy < dst->_h)
                        dst->_fb[dy * dst->_w + dx] = c;
                }
            }
        }
    }

    // Drawing primitives
    void drawPixel(int x, int y, uint16_t color) {
        if (x >= 0 && x < _w && y >= 0 && y < _h)
            _fb[y * _w + x] = color;
    }

    void drawFastHLine(int x, int y, int w, uint16_t color) {
        for (int i = 0; i < w; i++) drawPixel(x + i, y, color);
    }

    void drawFastVLine(int x, int y, int h, uint16_t color) {
        for (int i = 0; i < h; i++) drawPixel(x, y + i, color);
    }

    void fillRect(int x, int y, int w, int h, uint16_t color) {
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                drawPixel(x + i, y + j, color);
    }

    void drawRect(int x, int y, int w, int h, uint16_t color) {
        drawFastHLine(x, y, w, color);
        drawFastHLine(x, y + h - 1, w, color);
        drawFastVLine(x, y, h, color);
        drawFastVLine(x + w - 1, y, h, color);
    }

    void drawLine(int x0, int y0, int x1, int y1, uint16_t color) {
        // Bresenham's line algorithm
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
        int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
        int err = dx + dy;
        while (true) {
            drawPixel(x0, y0, color);
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }

    void drawCircle(int cx, int cy, int r, uint16_t color) {
        int x = r, y = 0, err = 1 - r;
        while (x >= y) {
            drawPixel(cx + x, cy + y, color); drawPixel(cx - x, cy + y, color);
            drawPixel(cx + x, cy - y, color); drawPixel(cx - x, cy - y, color);
            drawPixel(cx + y, cy + x, color); drawPixel(cx - y, cy + x, color);
            drawPixel(cx + y, cy - x, color); drawPixel(cx - y, cy - x, color);
            y++;
            if (err < 0) { err += 2 * y + 1; }
            else { x--; err += 2 * (y - x) + 1; }
        }
    }

    void fillCircle(int cx, int cy, int r, uint16_t color) {
        for (int y = -r; y <= r; y++)
            for (int x = -r; x <= r; x++)
                if (x * x + y * y <= r * r)
                    drawPixel(cx + x, cy + y, color);
    }

    // Text rendering
    void setCursor(int x, int y) { _cx = x; _cy = y; }
    void setTextColor(uint16_t fg, uint16_t bg = TFT_BLACK) { _fg = fg; _bg = bg; }
    void setTextSize(int s) { _textSize = s < 1 ? 1 : s; }

    void print(const char* text) {
        if (!text) return;
        while (*text) {
            drawChar(*text, _cx, _cy, _fg, _bg, _textSize);
            _cx += 6 * _textSize;
            text++;
        }
    }

    void printf(const char* fmt, ...) {
        char buf[256];
        va_list args;
        va_start(args, fmt);
        vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);
        print(buf);
    }

    int textWidth(const char* text) {
        return (int)strlen(text) * 6 * _textSize;
    }

    void setTextDatum(int) {}

private:
    uint16_t* _fb = nullptr;
    int _w = 0, _h = 0;
    int _cx = 0, _cy = 0;
    uint16_t _fg = TFT_WHITE, _bg = TFT_BLACK;
    int _textSize = 1;

    void drawChar(char c, int x, int y, uint16_t fg, uint16_t bg, int size) {
        if (c < 32 || c > 126) c = '?';
        const uint8_t* glyph = font6x8[c - 32];
        for (int col = 0; col < 6; col++) {
            uint8_t line = glyph[col];
            for (int row = 0; row < 8; row++) {
                uint16_t color = (line & (1 << row)) ? fg : bg;
                if (size == 1) {
                    if (color != TFT_BLACK || bg != TFT_BLACK)
                        drawPixel(x + col, y + row, color);
                } else {
                    for (int sy = 0; sy < size; sy++)
                        for (int sx = 0; sx < size; sx++)
                            if (color != TFT_BLACK || bg != TFT_BLACK)
                                drawPixel(x + col * size + sx, y + row * size + sy, color);
                }
            }
        }
    }
};

// ============================================================================
// M5Display - dummy, only used as constructor arg for M5Canvas
// ============================================================================
class M5Display {
public:
    void setBrightness(int) {}
    void setRotation(int) {}
    void fillScreen(uint16_t) {}
    void setTextSize(int) {}
    void setTextColor(uint16_t, uint16_t = 0) {}
    void setCursor(int, int) {}
    void print(const char*) {}
    void printf(const char*, ...) {}
};

// ============================================================================
// Keyboard_Class - simulates M5Cardputer keyboard
// ============================================================================
class Keyboard_Class {
public:
    struct KeysState {
        std::vector<char> word;
        bool tab = false;
        bool fn = false;
        bool del = false;
        bool enter = false;
    };

    void update() {
        _changed = SimBackend::keyboardChanged();
        _state = {};
        auto ks = SimBackend::getKeyState();
        _state.word = ks.word;
        _state.tab = ks.tab;
        _state.fn = ks.fn;
        _state.del = ks.del;
        _state.enter = ks.enter;
        _pressed = !_state.word.empty() || _state.tab || _state.fn || _state.enter;
    }

    bool isChange() { return _changed; }
    bool isPressed() { return _pressed; }
    KeysState keysState() { return _state; }
    bool isKeyPressed(char c) { return SimBackend::isKeyPressed(c); }

private:
    bool _changed = false;
    bool _pressed = false;
    KeysState _state;
};

// ============================================================================
// M5Cardputer class
// ============================================================================
struct M5Config {};

struct Power_Class {
    int getBatteryLevel() { return 75; }
};

struct Button_Class {
    // In sim, F1 key maps to G0 (BtnA)
    bool isPressed() { return SimBackend::isRawKeyDown(0x4000003A); } // SDLK_F1
    bool wasPressed() { return false; }
    bool pressedFor(uint32_t) { return false; }
};

class M5Cardputer_Class {
public:
    M5Display Display;
    Keyboard_Class Keyboard;
    Power_Class Power;
    Button_Class BtnA;

    void begin(M5Config) {
        SimBackend::init();
    }

    void update() {
        Keyboard.update();
    }
};

// Global M5 instance
inline M5Cardputer_Class& _getM5() {
    static M5Cardputer_Class inst;
    return inst;
}

#define M5Cardputer (_getM5())
#define M5 (_getM5())

// M5.config()
namespace {
    inline M5Config _m5config() { return M5Config{}; }
}

// Make M5.config() work via the global
struct M5Namespace {
    static M5Config config() { return M5Config{}; }
};
