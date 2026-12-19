#pragma once
#include "player.h"
#include "mp3dec.h"

enum { MP3_FRAMES = MAX_NGRAN * MAX_NSAMP };

typedef struct {
    const uint8_t *start, *end;
} Mp3Track;

typedef struct {
    HMP3Decoder decoder;
    unsigned char *next;
    int remaining, track, offset;
    short pcm[MP3_FRAMES * 2];
    int16_t previous;
    int gain, peak;
} Mp3Stream;

// Zero-initialize the stream once. Return 0 while active/paused, elapsed
// milliseconds on completion, or a negative decoder error.
int render_audio(Mp3Stream *s, Player *p, const Mp3Track tracks[TRACKS], int16_t *stereo);
