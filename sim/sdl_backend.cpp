#include "hal/M5Cardputer.h"
#include <SDL.h>
#include <cstdio>
#include <set>

#define DISPLAY_SCALE 4

static SDL_Window* gWindow = nullptr;
static SDL_Renderer* gRenderer = nullptr;
static SDL_Texture* gTexture = nullptr;

// Keyboard state
static bool gKeyChanged = false;
static std::set<SDL_Keycode> gKeysDown;
static std::set<SDL_Keycode> gKeysJustPressed; // only on initial press
static std::vector<char> gTypedChars;

static void rgb565to888(uint16_t c, uint8_t& r, uint8_t& g, uint8_t& b) {
    r = ((c >> 11) & 0x1F) << 3;
    g = ((c >> 5) & 0x3F) << 2;
    b = (c & 0x1F) << 3;
}

namespace SimBackend {

void init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        exit(1);
    }

    gWindow = SDL_CreateWindow(
        "Cardputer SOS Simulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        240 * DISPLAY_SCALE, 135 * DISPLAY_SCALE,
        SDL_WINDOW_SHOWN
    );
    gRenderer = SDL_CreateRenderer(gWindow, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    gTexture = SDL_CreateTexture(gRenderer,
        SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, 240, 135);

    SDL_StartTextInput();

    printf("[SIM] SDL2 window created (%dx%d @ %dx scale)\n", 240, 135, DISPLAY_SCALE);
    printf("[SIM] Controls:\n");
    printf("  TAB          = cycle screens\n");
    printf("  1-8          = jump to screen\n");
    printf("  Left Alt     = Fn key (for combos)\n");
    printf("  Alt+S        = SOS activate (hold 3s)\n");
    printf("  Alt+C        = SOS cancel (hold 3s)\n");
    printf("  SPACE        = hold 3s to start/stop recording\n");
    printf("  Enter        = toggle/select\n");
    printf("  Up/Down      = navigate\n");
    printf("  M            = place waypoint marker\n");
    printf("  ESC          = cancel\n");
    printf("  Alt+G        = toggle GPS simulation\n");
    printf("  Alt+L        = inject fake LoRa message\n");
}

void shutdown() {
    SDL_StopTextInput();
    if (gTexture) SDL_DestroyTexture(gTexture);
    if (gRenderer) SDL_DestroyRenderer(gRenderer);
    if (gWindow) SDL_DestroyWindow(gWindow);
    SDL_Quit();
    printf("[SIM] Shutdown complete\n");
}

void updateTexture(const uint16_t* framebuffer, int w, int h) {
    if (!gTexture || !framebuffer) return;
    uint8_t* pixels;
    int pitch;
    SDL_LockTexture(gTexture, NULL, (void**)&pixels, &pitch);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint16_t c = framebuffer[y * w + x];
            uint8_t r, g, b;
            rgb565to888(c, r, g, b);
            int idx = y * pitch + x * 3;
            pixels[idx] = r; pixels[idx+1] = g; pixels[idx+2] = b;
        }
    }
    SDL_UnlockTexture(gTexture);
}

void present() {
    SDL_RenderClear(gRenderer);
    SDL_RenderCopy(gRenderer, gTexture, NULL, NULL);
    SDL_RenderPresent(gRenderer);
}

bool pollEvents() {
    gKeyChanged = false;
    gTypedChars.clear();
    gKeysJustPressed.clear();

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_QUIT:
                return false;

            case SDL_KEYDOWN:
                if (!e.key.repeat) {
                    gKeysDown.insert(e.key.keysym.sym);
                    gKeysJustPressed.insert(e.key.keysym.sym);
                    gKeyChanged = true;

                    SDL_Keycode k = e.key.keysym.sym;
                    bool alt = (e.key.keysym.mod & KMOD_ALT) != 0;

                    // When Alt is held, generate chars for Fn combos
                    if (alt && k >= SDLK_a && k <= SDLK_z) {
                        gTypedChars.push_back((char)k);
                    }

                    // Special keys
                    if (k == SDLK_RETURN) gTypedChars.push_back('\n');
                    else if (k == SDLK_BACKSPACE) gTypedChars.push_back('\b');
                    else if (k == SDLK_ESCAPE) gTypedChars.push_back(27);
                    else if (k == SDLK_UP) gTypedChars.push_back(';');
                    else if (k == SDLK_DOWN) gTypedChars.push_back('.');
                    else if (k == SDLK_LEFT) gTypedChars.push_back(',');
                    else if (k == SDLK_RIGHT) gTypedChars.push_back('/');
                    else if (k == SDLK_SPACE && !alt) gTypedChars.push_back(' ');
                }
                break;

            case SDL_KEYUP:
                gKeysDown.erase(e.key.keysym.sym);
                gKeyChanged = true;
                break;

            case SDL_TEXTINPUT: {
                gKeyChanged = true;
                char c = e.text.text[0];
                if (c >= 32 && c < 127) {
                    gTypedChars.push_back(c);
                }
                break;
            }
        }
    }

    // Report changed if keys are held (for long-press timing)
    if (!gKeysDown.empty()) {
        gKeyChanged = true;
    }

    return true;
}

bool keyboardChanged() {
    return gKeyChanged;
}

bool anyKeyPressed() {
    return !gKeysDown.empty();
}

KeyState getKeyState() {
    KeyState ks;
    ks.word = gTypedChars;
    // TAB only on initial press (not on held-key repeat)
    ks.tab = gKeysJustPressed.count(SDLK_TAB) > 0;
    // Fn = Left Alt (not Ctrl, which kills process on macOS)
    ks.fn = gKeysDown.count(SDLK_LALT) > 0 || gKeysDown.count(SDLK_RALT) > 0;
    ks.enter = gKeysDown.count(SDLK_RETURN) > 0;
    ks.del = gKeysDown.count(SDLK_BACKSPACE) > 0;
    return ks;
}

bool isKeyPressed(char c) {
    return gKeysDown.count((SDL_Keycode)c) > 0;
}

bool isRawKeyDown(int sdlKey) {
    return gKeysDown.count((SDL_Keycode)sdlKey) > 0;
}

} // namespace SimBackend
