#pragma once
#include <string.h>
#include "player.h"

enum { W = 320, H = 240, ROWS = 16, STRIP_BYTES = W * ROWS * 2 };

static inline int lcd_page(const Player *p) {
    return 4 * p->track + 2 * p->mixer + p->playing;
}

// Skip the animal portrait when only the controls change. At 4 MHz sending
// the whole frame for every press would hide the feedback on short taps.
static inline bool lcd_changed(const Player *last, const Player *p, int y) {
    if (!last || last->track != p->track) return true;
    const bool focus = last->mixer != p->mixer;
    const bool key = last->pressed != p->pressed;
    if (y < 48)
        return focus || (key && p->mixer) || last->muted != p->muted || last->volume != p->volume;
    if (y >= 192)
        return focus || (key && !p->mixer) || last->playing != p->playing;
    return false;
}

static inline void lcd_pixel(uint8_t *strip, int x, int y, uint16_t rgb) {
    const int i = ((y % ROWS) * W + x) * 2;
    strip[i] = rgb >> 8;
    strip[i + 1] = rgb;
}

static inline void lcd_frame(uint8_t *strip, int y, int x0, int y0, int x1, int y1, uint16_t color) {
    for (int row = y; row < y + ROWS; ++row) {
        if (row < y0 || row > y1) continue;
        for (int x = x0; x <= x1; ++x) {
            if (row < y0 + 2 || row > y1 - 2 || x < x0 + 2 || x > x1 - 2)
                lcd_pixel(strip, x, row, color);
        }
    }
}

static inline void lcd_draw_strip(uint8_t *strip, const uint8_t *image, int y, const Player *p) {
    memcpy(strip, image + y * W * 2, STRIP_BYTES);
    const uint16_t red = 0xfa69, white = 0xffff;
    if (y == 16) {
        for (int bar = 0; bar < 10; ++bar) {
            uint16_t color = p->muted ? 0x4208 : bar >= p->volume ? 0x3187 :
                             p->mixer ? red : 0x3519;
            for (int row = 20; row < 32; ++row)
                for (int x = 0; x < 17; ++x)
                    lcd_pixel(strip, 60 + 20 * bar + x, row, color);
        }
        if (p->muted) {
            for (int x = 0; x < 12; ++x) {
                lcd_pixel(strip, 33 + x, 20 + x, white);
                lcd_pixel(strip, 44 - x, 20 + x, white);
            }
        }
    }
    if (p->mixer) {
        // Keep the focus visible at 0% and while muted.
        lcd_frame(strip, y, 56, 16, 261, 34, p->pressed == KEY_CENTER ? white : red);
        if (p->pressed == KEY_LEFT) lcd_frame(strip, y, 8, 12, 32, 38, white);
        if (p->pressed == KEY_RIGHT) lcd_frame(strip, y, 281, 12, 308, 38, white);
    } else if (p->pressed) {
        if (p->pressed == KEY_LEFT) lcd_frame(strip, y, 21, 193, 96, 223, red);
        if (p->pressed == KEY_RIGHT) lcd_frame(strip, y, 224, 193, 299, 223, red);
        if (p->pressed == KEY_CENTER) lcd_frame(strip, y, 103, 192, 217, 229, white);
    }
}
