#include "ui_manager.h"
#include "../i18n/strings.h"

// ============================================================================
// 12x12 pixel art waypoint icons - colored procedural drawings
// ============================================================================

static void drawIconWater(DisplayManager& d, int x, int y) {
    // Cyan water droplet with highlight
    uint16_t c = TFT_CYAN;
    // Pointed top
    d.drawPixel(x+5, y+0, c);
    d.drawLine(x+4, y+1, x+6, y+1, c);
    d.drawLine(x+3, y+2, x+7, y+2, c);
    // Body
    d.drawLine(x+2, y+3, x+8, y+3, c);
    d.drawLine(x+1, y+4, x+9, y+4, c);
    d.drawLine(x+1, y+5, x+9, y+5, c);
    d.drawLine(x+1, y+6, x+9, y+6, c);
    d.drawLine(x+1, y+7, x+9, y+7, c);
    d.drawLine(x+2, y+8, x+8, y+8, c);
    d.drawLine(x+3, y+9, x+7, y+9, c);
    d.drawLine(x+4, y+10, x+6, y+10, c);
    // Highlight
    d.drawPixel(x+3, y+4, TFT_WHITE);
    d.drawPixel(x+3, y+5, TFT_WHITE);
    d.drawPixel(x+4, y+3, TFT_WHITE);
}

static void drawIconRiver(DisplayManager& d, int x, int y) {
    // Two blue wavy lines with white arrow
    for (int i = 0; i < 12; i++) {
        int off1 = (int)(1.5 * sin(i * 0.9));
        int off2 = (int)(1.5 * sin(i * 0.9 + 2.0));
        d.drawPixel(x+i, y+3+off1, TFT_BLUE);
        d.drawPixel(x+i, y+4+off1, TFT_BLUE);
        d.drawPixel(x+i, y+7+off2, TFT_CYAN);
        d.drawPixel(x+i, y+8+off2, TFT_CYAN);
    }
    // Flow arrow
    d.drawLine(x+7, y+0, x+10, y+1, TFT_WHITE);
    d.drawPixel(x+9, y+0, TFT_WHITE);
    d.drawPixel(x+10, y+0, TFT_WHITE);
}

static void drawIconGate(DisplayManager& d, int x, int y) {
    // Wooden gate with arch top
    uint16_t wood = TFT_YELLOW;
    uint16_t dark = TFT_DARKGREY;
    // Left post
    d.drawLine(x+1, y+2, x+1, y+11, wood);
    d.drawLine(x+2, y+2, x+2, y+11, wood);
    // Right post
    d.drawLine(x+9, y+2, x+9, y+11, wood);
    d.drawLine(x+10, y+2, x+10, y+11, wood);
    // Arch
    d.drawLine(x+2, y+2, x+4, y+0, wood);
    d.drawLine(x+4, y+0, x+7, y+0, wood);
    d.drawLine(x+7, y+0, x+9, y+2, wood);
    // Horizontal bars
    d.drawLine(x+2, y+4, x+9, y+4, dark);
    d.drawLine(x+2, y+7, x+9, y+7, dark);
    // Vertical slats
    d.drawLine(x+4, y+4, x+4, y+11, dark);
    d.drawLine(x+7, y+4, x+7, y+11, dark);
    // Hinge dots
    d.drawPixel(x+2, y+5, TFT_WHITE);
    d.drawPixel(x+9, y+5, TFT_WHITE);
}

static void drawIconCamp(DisplayManager& d, int x, int y) {
    // Green tent with flag
    uint16_t c = TFT_GREEN;
    // Tent body
    d.drawLine(x+5, y+2, x+0, y+10, c);
    d.drawLine(x+6, y+2, x+11, y+10, c);
    d.drawLine(x+0, y+10, x+11, y+10, c);
    // Fill
    for (int row = 3; row < 10; row++) {
        int w = (row - 2) * 6 / 8;
        d.drawLine(x+5-w, y+row, x+6+w, y+row, c);
    }
    // Door opening
    d.drawLine(x+4, y+10, x+5, y+6, TFT_BLACK);
    d.drawLine(x+7, y+10, x+6, y+6, TFT_BLACK);
    d.drawLine(x+5, y+6, x+6, y+6, TFT_BLACK);
    // Flag
    d.drawPixel(x+5, y+1, TFT_RED);
    d.drawPixel(x+6, y+0, TFT_RED);
    d.drawPixel(x+7, y+0, TFT_RED);
    d.drawPixel(x+7, y+1, TFT_RED);
}

static void drawIconParking(DisplayManager& d, int x, int y) {
    // Blue square with white P
    d.fillRect(x+1, y+1, 10, 10, TFT_BLUE);
    d.drawRect(x+1, y+1, 10, 10, TFT_WHITE);
    // P letter
    d.drawLine(x+4, y+3, x+4, y+9, TFT_WHITE);
    d.drawLine(x+4, y+3, x+7, y+3, TFT_WHITE);
    d.drawPixel(x+8, y+4, TFT_WHITE);
    d.drawLine(x+7, y+5, x+8, y+5, TFT_WHITE);
    d.drawLine(x+4, y+5, x+7, y+5, TFT_WHITE);
}

static void drawIconJunction(DisplayManager& d, int x, int y) {
    // Hiking signpost: brown vertical pole with red arrow sign
    uint16_t pole = TFT_YELLOW;  // brown-ish
    uint16_t sign = TFT_RED;
    // Vertical pole
    d.drawLine(x+5, y+0, x+5, y+11, pole);
    d.drawLine(x+6, y+0, x+6, y+11, pole);
    // Top cap
    d.drawLine(x+4, y+0, x+7, y+0, pole);
    // Arrow sign pointing right (at y+3)
    d.fillRect(x+2, y+2, 7, 3, sign);
    // Arrow tip
    d.drawPixel(x+9, y+2, sign);
    d.drawPixel(x+10, y+3, sign);
    d.drawPixel(x+9, y+4, sign);
    // Second arrow sign pointing left (at y+6)
    d.fillRect(x+2, y+6, 7, 3, sign);
    // Arrow tip left
    d.drawPixel(x+1, y+6, sign);
    d.drawPixel(x+0, y+7, sign);
    d.drawPixel(x+1, y+8, sign);
}

static void drawIconDanger(DisplayManager& d, int x, int y) {
    // Red filled triangle with yellow exclamation mark
    uint16_t c = TFT_RED;
    // Filled triangle
    for (int row = 0; row <= 10; row++) {
        int halfW = (row * 5) / 10;
        d.drawLine(x+5-halfW, y+row, x+6+halfW, y+row, c);
    }
    // Yellow exclamation mark
    d.drawLine(x+5, y+2, x+5, y+6, TFT_YELLOW);
    d.drawLine(x+6, y+2, x+6, y+6, TFT_YELLOW);
    d.drawPixel(x+5, y+8, TFT_YELLOW);
    d.drawPixel(x+6, y+8, TFT_YELLOW);
}

static void drawIconShelter(DisplayManager& d, int x, int y) {
    // Mountain hut: red roof, white walls, window
    // Roof (filled red triangle)
    for (int row = 0; row <= 4; row++) {
        int hw = row + 1;
        d.drawLine(x+5-hw, y+row, x+6+hw, y+row, TFT_RED);
    }
    // Walls
    d.fillRect(x+1, y+5, 10, 6, TFT_WHITE);
    d.drawRect(x+1, y+5, 10, 6, TFT_WHITE);
    // Door
    d.fillRect(x+4, y+7, 3, 4, TFT_CYAN);
    // Window
    d.fillRect(x+8, y+6, 2, 2, TFT_YELLOW);
}

static void drawIconViewpoint(DisplayManager& d, int x, int y) {
    // Panoramic eye over mountains
    uint16_t c = TFT_CYAN;
    // Eye outline
    d.drawLine(x+0, y+4, x+3, y+1, c);
    d.drawLine(x+3, y+1, x+8, y+1, c);
    d.drawLine(x+8, y+1, x+11, y+4, c);
    d.drawLine(x+11, y+4, x+8, y+7, c);
    d.drawLine(x+8, y+7, x+3, y+7, c);
    d.drawLine(x+3, y+7, x+0, y+4, c);
    // Iris
    d.fillCircle(x+5, y+4, 2, TFT_GREEN);
    d.drawPixel(x+5, y+4, TFT_BLACK);
    // Highlight
    d.drawPixel(x+4, y+3, TFT_WHITE);
    // Mountains below
    d.drawLine(x+0, y+11, x+3, y+9, TFT_DARKGREY);
    d.drawLine(x+3, y+9, x+5, y+11, TFT_DARKGREY);
    d.drawLine(x+5, y+11, x+8, y+9, TFT_DARKGREY);
    d.drawLine(x+8, y+9, x+11, y+11, TFT_DARKGREY);
}

static void drawIconRuins(DisplayManager& d, int x, int y) {
    // Grey broken stone walls with scattered blocks
    uint16_t c = TFT_DARKGREY;
    uint16_t lt = TFT_WHITE;
    // Left wall (broken/jagged top)
    d.fillRect(x+0, y+3, 3, 8, c);
    d.fillRect(x+0, y+1, 2, 2, c);
    d.drawPixel(x+0, y+0, lt);
    // Right wall (shorter, more broken)
    d.fillRect(x+7, y+5, 3, 6, c);
    d.fillRect(x+8, y+3, 2, 2, c);
    d.drawPixel(x+9, y+2, lt);
    // Ground
    d.drawLine(x+0, y+11, x+11, y+11, c);
    // Fallen stones
    d.fillRect(x+4, y+9, 2, 2, c);
    d.drawPixel(x+5, y+7, c);
    d.drawPixel(x+11, y+9, c);
}

static void drawIconBridge(DisplayManager& d, int x, int y) {
    // Stone arch bridge over water
    uint16_t stone = TFT_ORANGE;
    // Deck surface
    d.drawLine(x+0, y+3, x+11, y+3, stone);
    d.drawLine(x+0, y+4, x+11, y+4, stone);
    // Arch underneath
    d.drawLine(x+1, y+5, x+3, y+7, stone);
    d.drawLine(x+3, y+7, x+5, y+8, stone);
    d.drawLine(x+5, y+8, x+6, y+8, stone);
    d.drawLine(x+6, y+8, x+8, y+7, stone);
    d.drawLine(x+8, y+7, x+10, y+5, stone);
    // Pillars
    d.drawLine(x+0, y+4, x+0, y+10, TFT_YELLOW);
    d.drawLine(x+1, y+4, x+1, y+10, TFT_YELLOW);
    d.drawLine(x+10, y+4, x+10, y+10, TFT_YELLOW);
    d.drawLine(x+11, y+4, x+11, y+10, TFT_YELLOW);
    // Water
    d.drawLine(x+3, y+10, x+8, y+10, TFT_BLUE);
    d.drawLine(x+2, y+11, x+9, y+11, TFT_CYAN);
    // Railing dots
    d.drawPixel(x+3, y+2, stone);
    d.drawPixel(x+5, y+2, stone);
    d.drawPixel(x+7, y+2, stone);
    d.drawPixel(x+9, y+2, stone);
}

static void drawIconFood(DisplayManager& d, int x, int y) {
    // Italian pizza margherita - round, with tomato, mozzarella, basil
    uint16_t crust = TFT_YELLOW;
    uint16_t sauce = TFT_RED;
    uint16_t mozz = TFT_WHITE;
    uint16_t basil = TFT_GREEN;
    // Round pizza base
    d.fillCircle(x+5, y+5, 5, sauce);
    // Crust ring
    d.drawCircle(x+5, y+5, 5, crust);
    // Mozzarella blobs
    d.fillCircle(x+4, y+3, 1, mozz);
    d.fillCircle(x+7, y+5, 1, mozz);
    d.fillCircle(x+3, y+6, 1, mozz);
    d.fillCircle(x+6, y+7, 1, mozz);
    // Basil leaves (small green pixels)
    d.drawPixel(x+5, y+4, basil);
    d.drawPixel(x+6, y+4, basil);
    d.drawPixel(x+4, y+7, basil);
    d.drawPixel(x+5, y+7, basil);
    d.drawPixel(x+7, y+3, basil);
}

// Icon drawing function table
typedef void (*IconDrawFn)(DisplayManager&, int, int);
static const IconDrawFn iconDrawFns[WP_TYPE_COUNT] = {
    drawIconWater,
    drawIconRiver,
    drawIconGate,
    drawIconCamp,
    drawIconParking,
    drawIconJunction,
    drawIconDanger,
    drawIconShelter,
    drawIconViewpoint,
    drawIconRuins,
    drawIconBridge,
    drawIconFood,
};

// Short labels for the grid (max ~7 chars to fit cells)
static const StringId wpLabels[WP_TYPE_COUNT] = {
    STR_WP_WATER, STR_WP_RIVER, STR_WP_GATE, STR_WP_CAMP,
    STR_WP_PARKING, STR_WP_JUNCTION, STR_WP_DANGER, STR_WP_SHELTER,
    STR_WP_VIEWPOINT, STR_WP_RUINS, STR_WP_BRIDGE, STR_WP_FOOD,
};

void drawWaypointSelector(DisplayManager& disp, int selectedIndex) {
    // Full-screen overlay
    int ox = 8;
    int oy = STATUS_BAR_HEIGHT + 1;
    int ow = DISPLAY_WIDTH - 16;
    int oh = DISPLAY_HEIGHT - STATUS_BAR_HEIGHT - 2;

    disp.fillRect(ox, oy, ow, oh, TFT_BLACK);
    disp.drawRect(ox, oy, ow, oh, TFT_CYAN);

    // Title
    disp.setTextSize(1);
    disp.setTextColor(TFT_CYAN);
    disp.setCursor(ox + 4, oy + 2);
    disp.print(tr(STR_WAYPOINT_PLACE));

    // Hint (right side of title)
    disp.setTextColor(TFT_DARKGREY);
    disp.setCursor(ox + ow - 90, oy + 2);
    disp.print("ENTER/ESC");

    // 4x3 grid
    int gridX = ox + 4;
    int gridY = oy + 14;
    int cellW = (ow - 8) / 4;   // ~54px per cell
    int cellH = (oh - 16) / 3;  // ~33px per cell

    for (int i = 0; i < WP_TYPE_COUNT; i++) {
        int col = i % 4;
        int row = i / 4;
        int cx = gridX + col * cellW;
        int cy = gridY + row * cellH;

        bool selected = (i == selectedIndex);

        // Selection highlight
        if (selected) {
            disp.drawRect(cx, cy, cellW - 2, cellH - 1, TFT_YELLOW);
        }

        // Draw icon centered in cell (icon is 12x12)
        int iconX = cx + (cellW - 14) / 2;
        int iconY = cy + 2;
        iconDrawFns[i](disp, iconX, iconY);

        // Label centered below icon
        disp.setTextSize(1);
        disp.setTextColor(selected ? TFT_YELLOW : TFT_DARKGREY);
        const char* label = tr(wpLabels[i]);
        int labelW = (int)strlen(label) * 6;
        int labelX = cx + (cellW - 2 - labelW) / 2;
        if (labelX < cx + 1) labelX = cx + 1;
        disp.setCursor(labelX, cy + 16);
        disp.print(label);
    }
}
