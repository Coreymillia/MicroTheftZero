#pragma once
// A compact Arduino_GFX-compatible drawing surface. The game's original
// headers draw through this API; on CardputerZero it writes RGB565 pixels into
// an off-screen canvas that LVGL presents.
#include "Arduino.h"
#include <cstdint>

#ifndef GFX_NOT_DEFINED
#define GFX_NOT_DEFINED -1
#endif

class Arduino_GFX {
public:
    Arduino_GFX(int16_t w, int16_t h) : _w(w), _h(h) {}
    virtual ~Arduino_GFX() = default;

    virtual bool begin(int32_t speed = GFX_NOT_DEFINED) { (void)speed; return true; }

    void setFramebuffer(uint16_t* fb) { _fb = fb; }
    int16_t width() const { return _w; }
    int16_t height() const { return _h; }

    virtual void writePixelPreclipped(int16_t x, int16_t y, uint16_t c);
    virtual void writeFillRectPreclipped(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c);
    virtual void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c);
    virtual void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c);

    void drawPixel(int16_t x, int16_t y, uint16_t c);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c);
    void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) { fillRect(x, y, w, h, c); }
    void fillScreen(uint16_t c);
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c);
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c);
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c);
    void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c);
    void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c);
    void drawCircle(int16_t x, int16_t y, int16_t r, uint16_t c);
    void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t c);
    void fillEllipse(int16_t x, int16_t y, int16_t rx, int16_t ry, uint16_t c);
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c);
    void fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t c);
    void fillArc(int16_t x, int16_t y, int16_t r, int16_t ir, int16_t start, int16_t end, uint16_t c);

    void draw16bitRGBBitmap(int16_t x, int16_t y, uint16_t* bitmap, int16_t w, int16_t h);
    void draw16bitRGBBitmapWithTranColor(int16_t x, int16_t y, uint16_t* bitmap,
                                         uint16_t transparent, int16_t w, int16_t h);

    void setTextSize(uint8_t s);
    void setTextColor(uint16_t c);
    void setCursor(int16_t x, int16_t y);
    void print(const char* text);

protected:
    int16_t _w;
    int16_t _h;
    uint16_t* _fb = nullptr;
    int16_t _cx = 0;
    int16_t _cy = 0;
    uint8_t _text_size = 1;
    uint16_t _text_color = 0xFFFF;
};
