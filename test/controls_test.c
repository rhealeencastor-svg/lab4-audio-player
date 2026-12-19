#include <assert.h>
#include <stdio.h>
#include "lcd_ui.h"

static void check_keys(void) {
    Player p = {.volume = 2};
    Controls c = {0};
    // A bounced edge shouldn't change the selected animal.
    assert(!poll_keys(&c, &p, KEY_RIGHT, 0));
    assert(!poll_keys(&c, &p, 0, 8));
    assert(!poll_keys(&c, &p, KEY_RIGHT, 15));
    assert(poll_keys(&c, &p, KEY_RIGHT, 35));
    assert(p.pressed == KEY_RIGHT && p.track == 0);
    assert(!poll_keys(&c, &p, KEY_RIGHT, 600));
    assert(!poll_keys(&c, &p, 0, 601));
    assert(poll_keys(&c, &p, 0, 621));
    assert(!p.pressed && p.track == 1);

    // A quick Center then Next must not autoplay the new animal.
    poll_keys(&c, &p, KEY_CENTER, 700);
    poll_keys(&c, &p, KEY_CENTER, 725);
    poll_keys(&c, &p, 0, 760);
    poll_keys(&c, &p, 0, 785);
    assert(c.deadline && !p.playing);
    poll_keys(&c, &p, KEY_RIGHT, 850);
    poll_keys(&c, &p, KEY_RIGHT, 875);
    poll_keys(&c, &p, 0, 900);
    poll_keys(&c, &p, 0, 925);
    poll_keys(&c, &p, 0, 1225);
    assert(!c.deadline && p.track == 2 && !p.playing);

    // A second press can start just before the double-click cutoff.
    poll_keys(&c, &p, KEY_CENTER, 1300);
    poll_keys(&c, &p, KEY_CENTER, 1325);
    poll_keys(&c, &p, 0, 1350);
    poll_keys(&c, &p, 0, 1375);
    poll_keys(&c, &p, KEY_CENTER, 1670);
    poll_keys(&c, &p, KEY_CENTER, 1695);
    poll_keys(&c, &p, 0, 1730);
    poll_keys(&c, &p, 0, 1755);
    assert(p.mixer && !p.playing && !p.muted);

    poll_keys(&c, &p, KEY_LEFT, 1800);
    poll_keys(&c, &p, KEY_LEFT, 1825);
    assert(p.pressed == KEY_LEFT && p.volume == 2);
    poll_keys(&c, &p, 0, 2000);
    poll_keys(&c, &p, 0, 2025);
    assert(!p.pressed && p.volume == 1);
    poll_keys(&c, &p, KEY_LEFT | KEY_RIGHT, 2100);
    poll_keys(&c, &p, KEY_LEFT | KEY_RIGHT, 2125);
    poll_keys(&c, &p, KEY_RIGHT, 2150);
    poll_keys(&c, &p, KEY_RIGHT, 2175);
    poll_keys(&c, &p, 0, 2200);
    poll_keys(&c, &p, 0, 2225);
    assert(!p.pressed && p.volume == 1 && p.track == 2);
}

static uint8_t pages[TRACKS * 4][W * H * 2];

static void check_strip(const Player *old, const Player *next) {
    uint8_t before[STRIP_BYTES], after[STRIP_BYTES];
    for (int y = 0; y < H; y += ROWS) {
        lcd_draw_strip(before, pages[lcd_page(old)], y, old);
        lcd_draw_strip(after, pages[lcd_page(next)], y, next);
        if (memcmp(before, after, sizeof before)) assert(lcd_changed(old, next, y));
    }
}

static void check_lcd(const char *filename) {
    FILE *file = fopen(filename, "rb");
    assert(file && fread(pages, 1, sizeof pages, file) == sizeof pages);
    assert(fgetc(file) == EOF);
    fclose(file);
    uint8_t strip[STRIP_BYTES];
    Player p = {.mixer = true, .muted = true};
    lcd_draw_strip(strip, pages[lcd_page(&p)], 16, &p);
    assert(strip[56*2] == 0xfa && strip[56*2+1] == 0x69);
    assert(strip[2*(4*W+33)] == 0xff);
    p.muted = false;
    lcd_draw_strip(strip, pages[lcd_page(&p)], 16, &p);
    assert(strip[56*2] == 0xfa && strip[56*2+1] == 0x69);
    for (int i = 0; i < TRACKS; ++i) {
        for (int mode = 0; mode < 2; ++mode) {
            Player base = {.track = i, .mixer = mode, .volume = 2};
            for (unsigned key = KEY_LEFT; key <= KEY_RIGHT; key <<= 1) {
                Player down = base;
                down.pressed = key;
                check_strip(&base, &down);
                check_strip(&down, &base);
                assert(lcd_changed(&base, &down, mode ? 16 : 192));
                assert(!lcd_changed(&base, &down, 96));
                int y = mode ? 16 : 192;
                uint8_t blank[STRIP_BYTES];
                lcd_draw_strip(blank, pages[lcd_page(&base)], y, &base);
                lcd_draw_strip(strip, pages[lcd_page(&down)], y, &down);
                assert(memcmp(strip, blank, sizeof strip));
            }
            Player next = base;
            next.mixer = !mode;
            check_strip(&base, &next);
            next = base;
            next.playing = true;
            check_strip(&base, &next);
            next.muted = true;
            next.volume = 0;
            check_strip(&base, &next);
            next.track = (i + 1) % TRACKS;
            check_strip(&base, &next);
        }
    }
}

int main(int argc, char **argv) {
    check_keys();
    for (int i = 1; i < argc; ++i) check_lcd(argv[i]);
    puts("PASS: button timing, release, double-click, red focus and LCD feedback");
    return 0;
}
