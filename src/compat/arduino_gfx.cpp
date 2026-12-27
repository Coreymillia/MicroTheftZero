#include "Arduino_GFX_Library.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

struct Glyph {
    uint8_t col[5];
};

Glyph glyph_for(char c) {
    switch (c) {
        case '0': return {{0x3E, 0x51, 0x49, 0x45, 0x3E}};
        case '1': return {{0x00, 0x42, 0x7F, 0x40, 0x00}};
        case '2': return {{0x42, 0x61, 0x51, 0x49, 0x46}};
        case '3': return {{0x21, 0x41, 0x45, 0x4B, 0x31}};
        case '4': return {{0x18, 0x14, 0x12, 0x7F, 0x10}};
        case '5': return {{0x27, 0x45, 0x45, 0x45, 0x39}};
        case '6': return {{0x3C, 0x4A, 0x49, 0x49, 0x30}};
        case '7': return {{0x01, 0x71, 0x09, 0x05, 0x03}};
        case '8': return {{0x36, 0x49, 0x49, 0x49, 0x36}};
        case '9': return {{0x06, 0x49, 0x49, 0x29, 0x1E}};
        case ':': return {{0x00, 0x36, 0x36, 0x00, 0x00}};
        case '-': return {{0x08, 0x08, 0x08, 0x08, 0x08}};
        case '=': return {{0x14, 0x14, 0x14, 0x14, 0x14}};
        case '+': return {{0x08, 0x08, 0x3E, 0x08, 0x08}};
        case 'A': return {{0x7E, 0x11, 0x11, 0x11, 0x7E}};
        case 'B': return {{0x7F, 0x49, 0x49, 0x49, 0x36}};
        case 'C': return {{0x3E, 0x41, 0x41, 0x41, 0x22}};
        case 'D': return {{0x7F, 0x41, 0x41, 0x22, 0x1C}};
        case 'E': return {{0x7F, 0x49, 0x49, 0x49, 0x41}};
        case 'F': return {{0x7F, 0x09, 0x09, 0x09, 0x01}};
        case 'G': return {{0x3E, 0x41, 0x49, 0x49, 0x7A}};
        case 'H': return {{0x7F, 0x08, 0x08, 0x08, 0x7F}};
        case 'I': return {{0x00, 0x41, 0x7F, 0x41, 0x00}};
        case 'J': return {{0x20, 0x40, 0x41, 0x3F, 0x01}};
        case 'K': return {{0x7F, 0x08, 0x14, 0x22, 0x41}};
        case 'L': return {{0x7F, 0x40, 0x40, 0x40, 0x40}};
        case 'M': return {{0x7F, 0x02, 0x0C, 0x02, 0x7F}};
        case 'N': return {{0x7F, 0x04, 0x08, 0x10, 0x7F}};
        case 'O': return {{0x3E, 0x41, 0x41, 0x41, 0x3E}};
        case 'P': return {{0x7F, 0x09, 0x09, 0x09, 0x06}};
        case 'Q': return {{0x3E, 0x41, 0x51, 0x21, 0x5E}};
        case 'R': return {{0x7F, 0x09, 0x19, 0x29, 0x46}};
        case 'S': return {{0x46, 0x49, 0x49, 0x49, 0x31}};
        case 'T': return {{0x01, 0x01, 0x7F, 0x01, 0x01}};
        case 'U': return {{0x3F, 0x40, 0x40, 0x40, 0x3F}};
        case 'V': return {{0x1F, 0x20, 0x40, 0x20, 0x1F}};
        case 'W': return {{0x3F, 0x40, 0x38, 0x40, 0x3F}};
        case 'X': return {{0x63, 0x14, 0x08, 0x14, 0x63}};
        case 'Y': return {{0x07, 0x08, 0x70, 0x08, 0x07}};
        case 'Z': return {{0x61, 0x51, 0x49, 0x45, 0x43}};
        case '!': return {{0x00, 0x00, 0x5F, 0x00, 0x00}};
        case '?': return {{0x02, 0x01, 0x51, 0x09, 0x06}};
        case '.': return {{0x00, 0x60, 0x60, 0x00, 0x00}};
        case ',': return {{0x00, 0x50, 0x30, 0x00, 0x00}};
        case '\'': return {{0x00, 0x05, 0x03, 0x00, 0x00}};
        case '%': return {{0x23, 0x13, 0x08, 0x64, 0x62}};
        case '(': return {{0x00, 0x1C, 0x22, 0x41, 0x00}};
        case ')': return {{0x00, 0x41, 0x22, 0x1C, 0x00}};
        case '/': return {{0x20, 0x10, 0x08, 0x04, 0x02}};
        case 's': return {{0x26, 0x49, 0x49, 0x49, 0x32}};
        case ' ': return {{0x00, 0x00, 0x00, 0x00, 0x00}};
        default: return {{0x00, 0x00, 0x00, 0x00, 0x00}};
    }
}

}  // namespace

void Arduino_GFX::writePixelPreclipped(int16_t x, int16_t y, uint16_t c) {
    if (_fb && x >= 0 && y >= 0 && x < _w && y < _h) {
        _fb[y * _w + x] = c;
    }
}

void Arduino_GFX::writeFillRectPreclipped(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
    if (!_fb || w <= 0 || h <= 0) return;
    for (int16_t row = 0; row < h; ++row) {
        uint16_t* line = _fb + (y + row) * _w + x;
        std::fill(line, line + w, c);
    }
}

void Arduino_GFX::writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) {
    drawFastHLine(x, y, w, c);
}

void Arduino_GFX::writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) {
    drawFastVLine(x, y, h, c);
}

void Arduino_GFX::drawPixel(int16_t x, int16_t y, uint16_t c) {
    if (x < 0 || y < 0 || x >= _w || y >= _h) return;
    writePixelPreclipped(x, y, c);
}

void Arduino_GFX::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    int16_t x0 = std::max<int16_t>(0, x);
    int16_t y0 = std::max<int16_t>(0, y);
    int32_t x1 = std::min<int32_t>(_w, static_cast<int32_t>(x) + w);
    int32_t y1 = std::min<int32_t>(_h, static_cast<int32_t>(y) + h);
    if (x1 <= x0 || y1 <= y0) return;
    writeFillRectPreclipped(x0, y0, static_cast<int16_t>(x1 - x0), static_cast<int16_t>(y1 - y0), c);
}

void Arduino_GFX::fillScreen(uint16_t c) {
    fillRect(0, 0, _w, _h, c);
}

void Arduino_GFX::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) {
    if (y < 0 || y >= _h || w <= 0) return;
    int32_t x0 = std::max<int32_t>(0, x);
    int32_t x1 = std::min<int32_t>(_w, static_cast<int32_t>(x) + w);
    if (x1 <= x0) return;
    writeFillRectPreclipped(static_cast<int16_t>(x0), y, static_cast<int16_t>(x1 - x0), 1, c);
}

void Arduino_GFX::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) {
    if (x < 0 || x >= _w || h <= 0) return;
    int32_t y0 = std::max<int32_t>(0, y);
    int32_t y1 = std::min<int32_t>(_h, static_cast<int32_t>(y) + h);
    if (y1 <= y0) return;
    writeFillRectPreclipped(x, static_cast<int16_t>(y0), 1, static_cast<int16_t>(y1 - y0), c);
}

void Arduino_GFX::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    drawFastHLine(x, y, w, c);
    drawFastHLine(x, y + h - 1, w, c);
    drawFastVLine(x, y, h, c);
    drawFastVLine(x + w - 1, y, h, c);
}

void Arduino_GFX::fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    r = std::max<int16_t>(0, std::min<int16_t>(r, std::min(w, h) / 2));
    if (r == 0) {
        fillRect(x, y, w, h, c);
        return;
    }
    for (int16_t row = 0; row < h; ++row) {
        int16_t dy = 0;
        if (row < r) dy = r - row;
        else if (row >= h - r) dy = row - (h - r) + 1;
        int16_t inset = 0;
        if (dy > 0) {
            const int32_t sq = static_cast<int32_t>(r) * r - static_cast<int32_t>(dy) * dy;
            const int16_t dx = static_cast<int16_t>(std::sqrt(static_cast<float>(std::max<int32_t>(0, sq))));
            inset = static_cast<int16_t>(r - dx);
        }
        const int16_t span = static_cast<int16_t>(w - 2 * inset);
        if (span > 0) fillRect(x + inset, y + row, span, 1, c);
    }
}

namespace {

bool in_rounded_rect(int32_t px, int32_t py, int32_t x, int32_t y,
                     int32_t w, int32_t h, int32_t r) {
    if (px < x || py < y || px >= x + w || py >= y + h) return false;
    if (r <= 0) return true;
    const int32_t cx = (px < x + r) ? x + r - 1 : (px >= x + w - r ? x + w - r : px);
    const int32_t cy = (py < y + r) ? y + r - 1 : (py >= y + h - r ? y + h - r : py);
    if (cx != px && cy != py) {
        const int32_t dx = px - cx;
        const int32_t dy = py - cy;
        return dx * dx + dy * dy <= r * r;
    }
    return true;
}

}  // namespace

void Arduino_GFX::drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    r = std::max<int16_t>(0, std::min<int16_t>(r, std::min(w, h) / 2));
    const int32_t x0 = std::max<int32_t>(0, x);
    const int32_t y0 = std::max<int32_t>(0, y);
    const int32_t x1 = std::min<int32_t>(_w, static_cast<int32_t>(x) + w);
    const int32_t y1 = std::min<int32_t>(_h, static_cast<int32_t>(y) + h);
    for (int32_t py = y0; py < y1; ++py) {
        for (int32_t px = x0; px < x1; ++px) {
            if (!in_rounded_rect(px, py, x, y, w, h, r)) continue;
            if (in_rounded_rect(px, py, x + 1, y + 1, w - 2, h - 2, std::max<int16_t>(0, r - 1))) continue;
            writePixelPreclipped(static_cast<int16_t>(px), static_cast<int16_t>(py), c);
        }
    }
}

void Arduino_GFX::drawCircle(int16_t x, int16_t y, int16_t r, uint16_t c) {
    if (r < 0) return;
    int16_t px = r;
    int16_t py = 0;
    int16_t err = 1 - r;
    while (px >= py) {
        drawPixel(x + px, y + py, c);
        drawPixel(x + py, y + px, c);
        drawPixel(x - py, y + px, c);
        drawPixel(x - px, y + py, c);
        drawPixel(x - px, y - py, c);
        drawPixel(x - py, y - px, c);
        drawPixel(x + py, y - px, c);
        drawPixel(x + px, y - py, c);
        ++py;
        if (err < 0) {
            err += 2 * py + 1;
        } else {
            --px;
            err += 2 * (py - px) + 1;
        }
    }
}

void Arduino_GFX::fillCircle(int16_t x, int16_t y, int16_t r, uint16_t c) {
    if (r < 0) return;
    for (int16_t dy = -r; dy <= r; ++dy) {
        const int32_t sq = static_cast<int32_t>(r) * r - static_cast<int32_t>(dy) * dy;
        const int16_t half = static_cast<int16_t>(std::sqrt(static_cast<float>(std::max<int32_t>(0, sq))));
        fillRect(x - half, y + dy, 2 * half + 1, 1, c);
    }
}

void Arduino_GFX::fillEllipse(int16_t x, int16_t y, int16_t rx, int16_t ry, uint16_t c) {
    if (rx < 0 || ry < 0) return;
    if (ry == 0) {
        fillRect(x - rx, y, 2 * rx + 1, 1, c);
        return;
    }
    for (int16_t dy = -ry; dy <= ry; ++dy) {
        const float t = static_cast<float>(dy) / static_cast<float>(ry);
        const int16_t half = static_cast<int16_t>(rx * std::sqrt(std::max(0.0f, 1.0f - t * t)));
        fillRect(x - half, y + dy, 2 * half + 1, 1, c);
    }
}

void Arduino_GFX::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c) {
    int32_t dx = std::abs(static_cast<int32_t>(x1) - x0);
    int32_t dy = -std::abs(static_cast<int32_t>(y1) - y0);
    int32_t sx = x0 < x1 ? 1 : -1;
    int32_t sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy;
    int32_t x = x0;
    int32_t y = y0;
    while (true) {
        drawPixel(static_cast<int16_t>(x), static_cast<int16_t>(y), c);
        if (x == x1 && y == y1) break;
        const int32_t e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y += sy;
        }
    }
}

void Arduino_GFX::fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                               int16_t x2, int16_t y2, uint16_t c) {
    float ax = x0, ay = y0;
    float bx = x1, by = y1;
    float cx = x2, cy = y2;
    if (ay > by) { std::swap(ax, bx); std::swap(ay, by); }
    if (by > cy) { std::swap(bx, cx); std::swap(by, cy); }
    if (ay > by) { std::swap(ax, bx); std::swap(ay, by); }
    if (cy <= 0 || ay >= _h) return;
    const int32_t yStart = std::max<int32_t>(0, static_cast<int32_t>(std::ceil(ay)));
    const int32_t yEnd = std::min<int32_t>(_h - 1, static_cast<int32_t>(std::floor(cy)));
    const float spanAC = cy - ay;
    if (spanAC <= 0.0001f) return;
    for (int32_t py = yStart; py <= yEnd; ++py) {
        const float y = static_cast<float>(py);
        const float xAC = ax + (cx - ax) * (y - ay) / spanAC;
        float xOther;
        if (y < by && by > ay) {
            xOther = ax + (bx - ax) * (y - ay) / (by - ay);
        } else if (cy > by) {
            xOther = bx + (cx - bx) * (y - by) / (cy - by);
        } else {
            xOther = xAC;
        }
        const float xmin = std::min(xAC, xOther);
        const float xmax = std::max(xAC, xOther);
        const int32_t px0 = static_cast<int32_t>(std::ceil(xmin - 0.5f));
        const int32_t px1 = static_cast<int32_t>(std::floor(xmax + 0.5f));
        if (px1 < 0 || px0 >= _w) continue;
        const int32_t clipped0 = std::max<int32_t>(0, px0);
        const int32_t clipped1 = std::min<int32_t>(_w - 1, px1);
        if (clipped1 >= clipped0) {
            fillRect(static_cast<int16_t>(clipped0), static_cast<int16_t>(py),
                     static_cast<int16_t>(clipped1 - clipped0 + 1), 1, c);
        }
    }
}

void Arduino_GFX::fillArc(int16_t x, int16_t y, int16_t r, int16_t ir,
                          int16_t start, int16_t end, uint16_t c) {
    if (r < 0) return;
    const int32_t r2 = static_cast<int32_t>(r) * r;
    const int32_t ir2 = static_cast<int32_t>(std::max<int16_t>(0, ir)) * std::max<int16_t>(0, ir);
    for (int16_t dy = -r; dy <= r; ++dy) {
        for (int16_t dx = -r; dx <= r; ++dx) {
            const int32_t d2 = static_cast<int32_t>(dx) * dx + static_cast<int32_t>(dy) * dy;
            if (d2 > r2 || d2 < ir2) continue;
            float a = std::atan2(static_cast<float>(dy), static_cast<float>(dx)) * 180.0f / PI;
            while (a < 0.0f) a += 360.0f;
            if (a >= start && a <= end) drawPixel(x + dx, y + dy, c);
        }
    }
}

void Arduino_GFX::draw16bitRGBBitmap(int16_t x, int16_t y, uint16_t* bitmap,
                                     int16_t w, int16_t h) {
    if (!bitmap || w <= 0 || h <= 0) return;
    for (int16_t row = 0; row < h; ++row) {
        const int16_t py = y + row;
        if (py < 0 || py >= _h) continue;
        for (int16_t col = 0; col < w; ++col) {
            const int16_t px = x + col;
            if (px < 0 || px >= _w) continue;
            writePixelPreclipped(px, py, bitmap[row * w + col]);
        }
    }
}

void Arduino_GFX::draw16bitRGBBitmapWithTranColor(int16_t x, int16_t y, uint16_t* bitmap,
                                                  uint16_t transparent, int16_t w, int16_t h) {
    if (!bitmap || w <= 0 || h <= 0) return;
    for (int16_t row = 0; row < h; ++row) {
        const int16_t py = y + row;
        if (py < 0 || py >= _h) continue;
        for (int16_t col = 0; col < w; ++col) {
            const int16_t px = x + col;
            if (px < 0 || px >= _w) continue;
            const uint16_t pixel = bitmap[row * w + col];
            if (pixel != transparent) writePixelPreclipped(px, py, pixel);
        }
    }
}

void Arduino_GFX::setTextSize(uint8_t s) { _text_size = std::max<uint8_t>(1, s); }
void Arduino_GFX::setTextColor(uint16_t c) { _text_color = c; }
void Arduino_GFX::setCursor(int16_t x, int16_t y) { _cx = x; _cy = y; }

void Arduino_GFX::print(const char* text) {
    if (!text) return;
    const int32_t scale = _text_size;
    int32_t cursorX = _cx;
    for (const char* p = text; *p; ++p) {
        const Glyph glyph = glyph_for(*p);
        for (int32_t col = 0; col < 5; ++col) {
            const uint8_t bits = glyph.col[col];
            for (int32_t row = 0; row < 7; ++row) {
                if (bits & (1u << row)) {
                    fillRect(static_cast<int16_t>(cursorX + col * scale),
                             static_cast<int16_t>(_cy + row * scale),
                             static_cast<int16_t>(scale), static_cast<int16_t>(scale),
                             _text_color);
                }
            }
        }
        cursorX += 6 * scale;
    }
    _cx = static_cast<int16_t>(cursorX);
}
