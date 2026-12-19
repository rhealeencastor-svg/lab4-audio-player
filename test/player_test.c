#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "mp3_player.h"

#ifdef LAB4_LCD_TEST
static const char *const files[]={
    "media/lcd/wake_up.mp3","media/lcd/santa.mp3",
    "media/lcd/ringtone.mp3","media/lcd/reveille.mp3"
};
static const int frames[]={905,370,245,714};
#else
static const char *const files[]={"media/dog.mp3","media/donkey.mp3","media/goose.mp3","media/sheep.mp3"};
static const int frames[]={151,659,423,329};  // Includes the MP3 Info frame
#endif
_Static_assert(sizeof files/sizeof files[0]==TRACKS, "Missing track file");
_Static_assert(sizeof frames/sizeof frames[0]==TRACKS, "Missing frame count");

static Controls c;
static Player p={.volume=2};
static int now;
static void press(int key) {
    poll_keys(&c,&p,key,now);
    poll_keys(&c,&p,key,now+25);
    poll_keys(&c,&p,0,now+55);
    poll_keys(&c,&p,0,now+80);
    now+=100;
}
static void center(void) { press(2); now+=310; poll_keys(&c,&p,0,now); }

static void check_levels(const Mp3Track tracks[TRACKS], int index, int boot_peak) {
    Mp3Stream stream={0};
    int16_t out[BLOCK*2];
    int last=-1;
    int blocks=frames[index]*(MP3_FRAMES/BLOCK);
    int duration=frames[index]*MP3_FRAMES*1000/RATE;
    printf("%s peaks from 0 to 100%%",files[index]);
    for (int volume=0;volume<=10;volume++) {
        Player state={.track=index,.playing=true,.volume=volume};
        int peak=0;
        for (int j=0;j<blocks;j++) {
            assert(state.playing);
            int ms=render_audio(&stream,&state,tracks,out);
            assert(ms==(j==blocks-1 ? duration : 0));
            for (int k=0;k<BLOCK;k++) {
                int sample=abs(out[2*k]);
                if (sample>peak) peak=sample;
                assert(out[2*k]==out[2*k+1]);
            }
        }
        assert(!state.playing && !state.position && !stream.decoder && stream.peak==peak);
        assert(peak>last && peak<30000);
        if (volume==0) assert(peak==0);
        if (volume==2) assert(peak==boot_peak);
#ifdef LAB4_LCD_TEST
        if (volume==10) assert(peak>=9000 && peak<=27000);
#else
        if (volume==10) assert(peak>19000);
#endif
        printf(" %d",peak);
        last=peak;
    }
    puts("");
}

int main(void) {
    Mp3Track tracks[TRACKS];
    static Mp3Stream stream;
    int16_t out[2*BLOCK];
    for (int i=0;i<TRACKS;i++) {
        FILE *f=fopen(files[i],"rb");
        assert(f && !fseek(f,0,SEEK_END));
        long n=ftell(f);
        assert(n>0 && !fseek(f,0,SEEK_SET));
        unsigned char *data=malloc(n);
        assert(data && fread(data,1,n,f)==n);
        fclose(f);
        tracks[i]=(Mp3Track){data,data+n};
    }
    for (int i=0;i<TRACKS;i++) {
        assert(p.track==i);
        center();
        assert(p.playing);
        int peak=0, ms=0;
        int blocks=frames[i]*(MP3_FRAMES/BLOCK);
        for (int j=0;j<blocks;j++) {
            ms=render_audio(&stream,&p,tracks,out);
            assert(ms>=0 && (ms>0)==(j==blocks-1));
            for(int k=0;k<BLOCK;k++) {
                int level=abs(out[k*2]);
                if (level>peak) peak=level;
                assert(out[k*2]==out[k*2+1]);
            }
        }
        printf("%s %d ms peak %d at 20%%\n",files[i],ms,peak);
        assert(peak>100 && peak<=5243 && !p.playing && !p.position && !stream.decoder);
        check_levels(tracks,i,peak);
        press(4);
    }
    assert(!p.track);
    press(1); assert(p.track==3);
    center(); assert(!render_audio(&stream,&p,tracks,out)); center();
    assert(!render_audio(&stream,&p,tracks,out)); assert(!p.playing && p.position==BLOCK);
    press(2); press(2); assert(p.mixer && !p.playing);
    for(int i=0;i<15;i++) press(1);
    assert(p.volume==0);
    for(int i=0;i<15;i++) press(4);
    assert(p.volume==10);
    center(); assert(p.muted);
    press(2); press(2); center(); assert(!p.mixer && p.playing);
    for(int j=0;j<50;j++) {
        assert(!render_audio(&stream,&p,tracks,out));
        for(int k=0;k<BLOCK*2;k++) assert(out[k]==0);
    }
    press(2); press(2); center(); assert(!p.muted && p.playing);
    press(2); press(2); press(4);
    assert(!p.playing && !p.position && p.track==0);
    assert(!render_audio(&stream,&p,tracks,out) && !stream.decoder);
    tracks[0].end=tracks[0].start+4;
    center();
    assert(render_audio(&stream,&p,tracks,out)<0 && !p.playing && !stream.decoder);
    for(int i=0;i<TRACKS;i++) free((void*)tracks[i].start);
    puts("PASS: four clips, stereo, auto-stop, wrap, pause/resume, mode, volume and mute");
}
