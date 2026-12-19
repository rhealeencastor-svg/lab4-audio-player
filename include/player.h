#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { TRACKS = 4, RATE = 44100, BLOCK = 384 };
enum { KEY_LEFT = 1, KEY_CENTER = 2, KEY_RIGHT = 4 };
enum { DEBOUNCE_MS = 20, DOUBLE_CLICK_MS = 300 };

typedef struct {
    int track, volume, position;
    bool playing, muted, mixer;
    unsigned pressed;
} Player;

typedef struct {
    unsigned sample;
    int64_t changed, deadline;
    bool blocked, second;
} Controls;

static inline void step_player(Player *p, int delta) {
    if (p->mixer) {
        const int v = p->volume + delta;
        p->volume = v < 0 ? 0 : v > 10 ? 10 : v;
    } else {
        p->track = (p->track + delta + TRACKS) % TRACKS;
        p->position = 0;
        p->playing = false;
    }
}

// Each bit represents one button held low. All times here are milliseconds.
static inline bool poll_keys(Controls *c, Player *p, unsigned mask, int64_t now) {
    if (mask != c->sample) {
        c->sample = mask;
        c->changed = now;
    }

    // A second press just before the deadline must finish debouncing first.
    bool redraw = false;
    if (c->deadline && now >= c->deadline && (!mask || c->changed >= c->deadline)) {
        c->deadline = 0;
        if (p->mixer) p->muted = !p->muted;
        else p->playing = !p->playing;
        redraw = true;
    }
    if (now - c->changed < DEBOUNCE_MS) return redraw;
    if (c->blocked) {
        if (!mask) c->blocked = false;
        return redraw;
    }
    if (mask == p->pressed) return redraw;

    const unsigned previous = p->pressed;
    if ((mask & (mask - 1u)) || (mask && previous)) {
        // Overlapping presses are ambiguous. Wait for all buttons to release.
        c->blocked = true;
        c->deadline = 0;
        c->second = false;
        p->pressed = 0;
        return true;
    }

    p->pressed = mask;
    if (mask) {
        // A side button cancels a pending click from the previous track.
        c->second = mask == KEY_CENTER && c->deadline != 0;
        c->deadline = 0;
        return true;
    }

    // Highlight on press, perform the action once on release.
    if (previous == KEY_CENTER) {
        if (c->second) p->mixer = !p->mixer;
        else c->deadline = now + DOUBLE_CLICK_MS;
        c->second = false;
    } else {
        step_player(p, previous == KEY_LEFT ? -1 : 1);
    }
    return true;
}
