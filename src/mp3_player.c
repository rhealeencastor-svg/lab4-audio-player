#include <string.h>
#include "mp3_player.h"

_Static_assert(MP3_FRAMES % BLOCK == 0, "Render whole MP3 frames in equal blocks");

// Preserve the original 0–20% levels. Above 20%, ease in the extra
// gain so the first tap doesn't make a sudden jump. 3200 means unity.
enum { UNITY=3200, STEP=256, QUIET_STEPS=2, PEAK_LIMIT=30000 };
static int target_gain(const Player *p) {
    static const int full_percent[TRACKS]={
#ifdef LAB4_LCD_TEST
        100, 100, 100, 100  // Already matched for loudness when encoded.
#else
        225,  // Dog
         92,  // Donkey already approaches full scale
        230,  // Goose
        320   // Sheep
#endif
    };
    if (p->muted) return 0;
    int base=p->volume*STEP;
    if (p->volume<=QUIET_STEPS) return base;
    int extra=full_percent[p->track]*UNITY/100-10*STEP;
    int n=p->volume-QUIET_STEPS;
    int span=10-QUIET_STEPS;
    return base+extra*n*n/(span*span);
}

static void close_track(Mp3Stream *s) {
    if (s->decoder) MP3FreeDecoder(s->decoder);
    s->decoder=NULL;
    s->offset=0;
    s->gain=0;
}

static int open_track(Mp3Stream *s, const Mp3Track *track, int index) {
    // Helix advances the input pointer but reads the flash bytes in place.
    s->next=(unsigned char *)track->start;
    s->remaining=(uintptr_t)track->end-(uintptr_t)track->start;
    s->track=index;
    if (s->remaining>=10 && !memcmp(s->next,"ID3",3)) {
        int tag=0;
        for (int i=6;i<10;i++) tag=(tag<<7)|(s->next[i]&127);
        tag+=10;
        if (tag>=s->remaining) return ERR_MP3_INVALID_FRAMEHEADER;
        s->next+=tag;
        s->remaining-=tag;
    }
    s->decoder=MP3InitDecoder();
    return s->decoder ? 0 : ERR_MP3_OUT_OF_MEMORY;
}

static int decode_frame(Mp3Stream *s) {
    // The bundled files use MPEG-1 Layer III, 44.1 kHz stereo.
    if (s->remaining<38 || MP3FindSyncWord(s->next,2)!=0) return ERR_MP3_INVALID_FRAMEHEADER;
    int err=MP3Decode(s->decoder,&s->next,&s->remaining,s->pcm,0);
    if (err) return err;
    MP3FrameInfo info;
    MP3GetLastFrameInfo(s->decoder,&info);
    if (info.samprate!=RATE || info.nChans!=2 || info.bitsPerSample!=16 ||
        info.outputSamps!=2*MP3_FRAMES) return ERR_MP3_INVALID_FRAMEHEADER;
    return 0;
}

int render_audio(Mp3Stream *s, Player *p, const Mp3Track tracks[TRACKS], int16_t *stereo) {
    if (s->track!=p->track) close_track(s);
    if (!p->playing) {
        memset(stereo,0,BLOCK*2*sizeof *stereo);
        // Briefly ramp down the last sample on pause or track change.
        for (int i=0;i<64 && s->previous;i++)
            stereo[2*i]=stereo[2*i+1]=s->previous*(63-i)/64;
        s->previous=s->gain=0;
        return 0;
    }
    int err=s->decoder ? 0 : open_track(s,&tracks[p->track],p->track);
    if (!err && !s->offset) err=decode_frame(s);
    if (err) {
        memset(stereo,0,BLOCK*2*sizeof *stereo);
        close_track(s);
        s->previous=p->position=0;
        p->playing=false;
        return err;
    }

    // Keep the original ramp for small steps. Even a full mute finishes
    // within 256 samples (5.8 ms) and never jumps directly to the target.
    int target=target_gain(p);
    int distance=target>s->gain ? target-s->gain : s->gain-target;
    int step=(distance+255)/256;
    if (step<10) step=10;
    if (!p->position) s->peak=0;
    for (int i=0;i<BLOCK;i++) {
        int delta=target-s->gain;
        s->gain+=delta>step ? step : delta< -step ? -step : delta;
        int k=2*(s->offset+i);
        int mono=(s->pcm[k]+s->pcm[k+1])/2;
        int y=mono*s->gain/UNITY;
        // Guard against overflow if a recording is replaced by a louder file.
        if (y>PEAK_LIMIT) y=PEAK_LIMIT;
        if (y< -PEAK_LIMIT) y= -PEAK_LIMIT;
        int level=y<0 ? -y : y;
        if (level>s->peak) s->peak=level;
        stereo[2*i]=stereo[2*i+1]=(int16_t)y;
    }
    s->previous=stereo[2*BLOCK-1];
    p->position+=BLOCK;
    s->offset=(s->offset+BLOCK)%MP3_FRAMES;
    if (s->offset || s->remaining) return 0;
    int ms=(int)((int64_t)p->position*1000/RATE);
    close_track(s);
    p->position=0;
    p->playing=false;
    return ms;
}
