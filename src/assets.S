#include "sdkconfig.h"
.section .rodata.lab4,"a"
.balign 4
.global _binary_screens_bin_start, _binary_screens_bin_end
_binary_screens_bin_start:
#ifdef LAB4_LCD_TEST
.incbin "src/lcd_test.bin"
#elif defined(LAB4_OLED)
.incbin "src/oled.bin"
#else
.incbin "src/screens.bin"
#endif
_binary_screens_bin_end:

#ifdef LAB4_LCD_TEST
#define TRACK0 "media/lcd/wake_up.mp3"
#define TRACK1 "media/lcd/santa.mp3"
#define TRACK2 "media/lcd/ringtone.mp3"
#define TRACK3 "media/lcd/reveille.mp3"
#else
#define TRACK0 "media/dog.mp3"
#define TRACK1 "media/donkey.mp3"
#define TRACK2 "media/goose.mp3"
#define TRACK3 "media/sheep.mp3"
#endif

.balign 4
.global clip0_start, clip0_end
clip0_start:
.incbin TRACK0
clip0_end:

.balign 4
.global clip1_start, clip1_end
clip1_start:
.incbin TRACK1
clip1_end:

.balign 4
.global clip2_start, clip2_end
clip2_start:
.incbin TRACK2
clip2_end:

.balign 4
.global clip3_start, clip3_end
clip3_start:
.incbin TRACK3
clip3_end:
