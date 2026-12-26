#pragma once
// Board: CardputerZero (aarch64 Linux, 320x170 display, physical keyboard).
// The display is presented by LVGL; the game draws into the plain RGB565
// framebuffer declared in platform/mtz_video.h.
#include <Arduino_GFX_Library.h>
#include "platform/mtz_video.h"
#include "platform/mtz_input.h"

#define SCREEN_W       mtz::kScreenWidth
#define SCREEN_H       mtz::kScreenHeight
#define SCREEN_ROUND   0
#define SCREEN_SHAPE        screen::LANDSCAPE
#define SCREEN_SHAPE_LYING  screen::LANDSCAPE

#define SCREEN_TURNS   0
#define STEERS_BY_TILT 0
#define HAS_WORLD      1

#define MTZ_CARDPUTERZERO 1

namespace board {

class MainCanvas : public Arduino_GFX {
public:
    MainCanvas() : Arduino_GFX(SCREEN_W, SCREEN_H) { setFramebuffer(mtz::frame); }
    bool begin(int32_t speed = GFX_NOT_DEFINED) override {
        (void)speed;
        setFramebuffer(mtz::frame);
        return true;
    }
};

inline MainCanvas canvasImpl;
inline Arduino_GFX *canvas = &canvasImpl;

// The free-city renderer draws 240x240 at one byte per pixel with a palette.
// It is scaled to 170x170 and centered on the 320x170 display.
inline uint8_t cityPixels[240 * 240];

void begin() {}
bool update(bool) { return false; }
int takeClicks() { return mtz_input::take_clicks(); }
bool takePress() { return mtz_input::take_press(); }
int wantedLane() { return -1; }
int batteryPercent() { return -1; }
void show() {}
uint8_t *smallFrame() { return cityPixels; }

inline uint16_t to565(uint32_t c) {
    return static_cast<uint16_t>(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F));
}

inline void presentCity(const uint8_t *src, const uint32_t *colors) {
    uint16_t lut[256];
    for (int i = 0; i < 256; ++i) lut[i] = to565(colors ? colors[i] : 0x0a0014u);
    const int dst = mtz::kScreenHeight;           // 170
    const int ox = (mtz::kScreenWidth - dst) / 2; // 75
    const uint16_t bar = to565(0x0a0014u);
    for (int y = 0; y < mtz::kScreenHeight; ++y) {
        uint16_t *row = mtz::frame + y * mtz::kScreenWidth;
        for (int x = 0; x < ox; ++x) row[x] = bar;
        for (int x = ox + dst; x < mtz::kScreenWidth; ++x) row[x] = bar;
    }
    for (int y = 0; y < dst; ++y) {
        const int sy = (y * 240) / dst;
        const uint8_t *srcRow = src + sy * 240;
        uint16_t *dstRow = mtz::frame + y * mtz::kScreenWidth + ox;
        for (int x = 0; x < dst; ++x) {
            const int sx = (x * 240) / dst;
            dstRow[x] = lut[srcRow[sx]];
        }
    }
}

}  // namespace board
