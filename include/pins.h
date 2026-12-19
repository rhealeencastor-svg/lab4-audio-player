#pragma once
#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32
#define LEFT 32
#define CENTER 33
#define RIGHT 25
#define TFT_CS 23
#define TFT_DC 22
#define TFT_RST 21
#define TFT_MOSI 19
#define TFT_CLK 18
#define AUDIO_BCLK 14
#define AUDIO_WS 26
#define AUDIO_DATA 27
#elif CONFIG_IDF_TARGET_ESP32S3
#define LEFT 4
#define CENTER 5
#define RIGHT 6
#define TFT_CS 10
#define TFT_MOSI 11
#define TFT_CLK 12
#define TFT_DC 13
#define TFT_RST 14
#define AUDIO_BCLK 15
#define AUDIO_WS 16
#define AUDIO_DATA 17
#else
#error "Select wroom or esp32s3_n16r8"
#endif
