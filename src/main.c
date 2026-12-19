#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/i2s_std.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "pins.h"
#include "mp3_player.h"

extern const uint8_t screens[] asm("_binary_screens_bin_start");
extern const uint8_t screen_end[] asm("_binary_screens_bin_end");
extern const uint8_t clip0_start[], clip0_end[], clip1_start[], clip1_end[];
extern const uint8_t clip2_start[], clip2_end[], clip3_start[], clip3_end[];
static const Mp3Track tracks[TRACKS]={
    {clip0_start, clip0_end}, {clip1_start, clip1_end},
    {clip2_start, clip2_end}, {clip3_start, clip3_end}
};
static QueueHandle_t updates;
static const int buttons[]={LEFT,CENTER,RIGHT};
#ifdef LAB4_LCD_TEST
static const char *names[TRACKS]={"Wake Up","Santa","Ringtone","Reveille"};
// The on-board BOOT switch is a reference input, independent of the breadboard.
// Read only after startup, and never feed it into the playback controls.
static void report_inputs(unsigned mask, int64_t now) {
    static int64_t next_report;
    static unsigned previous;
    unsigned levels=(~mask&7u) | ((unsigned)gpio_get_level(GPIO_NUM_0)<<3);
    if (levels!=previous || now>=next_report) {
        ESP_LOGI("Lab4","Inputs (0=pressed) D32=%u D33=%u D25=%u BOOT=%u",
                 levels&1,(levels>>1)&1,(levels>>2)&1,(levels>>3)&1);
        previous=levels;
        next_report=now+5000000;
    }
}
#else
static const char *names[TRACKS]={"Dog","Donkey","Goose","Sheep"};
#endif
#ifdef LAB4_OLED
#include "oled.inc"
#else
enum { W=320,H=240,ROWS=16 };
static DMA_ATTR uint8_t strip[W*ROWS*2];
static SemaphoreHandle_t transferred;

static bool transfer_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *ev, void *ctx) {
    BaseType_t wake=pdFALSE;
    xSemaphoreGiveFromISR(transferred,&wake);
    return wake==pdTRUE;
}

static void send_strip(esp_lcd_panel_handle_t panel, int y) {
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel,0,y,W,y+ROWS,strip));
    ESP_ERROR_CHECK(xSemaphoreTake(transferred,pdMS_TO_TICKS(500)) == pdTRUE
                    ? ESP_OK : ESP_ERR_TIMEOUT);
}

static void display_task(void *arg) {
    ESP_LOGI("LCD","ST7789 CS=%d DC=%d RST=%d MOSI=%d SCK=%d",
             TFT_CS,TFT_DC,TFT_RST,TFT_MOSI,TFT_CLK);
    transferred=xSemaphoreCreateBinary();
    assert(transferred);
    spi_bus_config_t bus={.mosi_io_num=TFT_MOSI,.miso_io_num=-1,.sclk_io_num=TFT_CLK,
        .quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=sizeof strip};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO));
    esp_lcd_panel_io_spi_config_t cfg={.cs_gpio_num=TFT_CS,.dc_gpio_num=TFT_DC,
        .pclk_hz=4000000,.lcd_cmd_bits=8,.lcd_param_bits=8,.trans_queue_depth=1,
        .on_color_trans_done=transfer_done};
    esp_lcd_panel_io_handle_t io;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST,&cfg,&io));
    esp_lcd_panel_dev_config_t lcd={.reset_gpio_num=TFT_RST,.bits_per_pixel=16,
        .rgb_ele_order=LCD_RGB_ELEMENT_ORDER_RGB};
    esp_lcd_panel_handle_t panel;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io,&lcd,&panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    vTaskDelay(pdMS_TO_TICKS(150));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel,true));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel,true,false));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel,true));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel,true));
    // A short test pattern distinguishes panel startup from artwork problems.
    const uint16_t bars[]={0xffff,0xf800,0x07e0,0x001f};
    for (int i=0;i<W*ROWS;i++) {
        uint16_t color=bars[(i%W)/(W/4)];
        strip[2*i]=color>>8;
        strip[2*i+1]=color;
    }
    for (int y=0;y<H;y+=ROWS) send_strip(panel,y);
    ESP_LOGI("LCD","SPI test pattern sent");
#ifdef LAB4_LCD_TEST
    vTaskDelay(pdMS_TO_TICKS(900));
#else
    vTaskDelay(pdMS_TO_TICKS(2500));
#endif
    Player p;
    while (xQueueReceive(updates,&p,portMAX_DELAY)) {
        int page=4*p.track+2*p.mixer+p.playing;
        const uint8_t *image=screens+page*W*H*2;
        for (int y=0;y<H;y+=ROWS) {
            memcpy(strip,image+y*W*2,sizeof strip);
            // Overlay volume segments and mute indicator on the selected page.
            for (int row=y;row<y+ROWS && row<32;row++) {
                if (row<20) continue;
                for (int x=60;x<260;x++) {
                    if ((x-60)%20>=17) continue;
                    int i=((row-y)*W+x)*2;
                    uint16_t color=p.muted?0x4208:(x-60)/20<p.volume?
                        (p.mixer?0xfa69:0x3519):0x3187;
                    strip[i]=color>>8;
                    strip[i+1]=color;
                }
            }
            if (p.muted && y==16) {
                for(int x=0;x<12;x++) for(int j=0;j<2;j++) {
                    int i=((4+x)*W+33+(j?11-x:x))*2;
                    strip[i]=0xff; strip[i+1]=0xff;
                }
            }
            send_strip(panel,y);
        }
        ESP_LOGI("LCD","SPI frame sent: %s",names[p.track]);
    }
}

#endif

void app_main(void) {
#ifdef LAB4_OLED
    const size_t screen_bytes=TRACKS*8*W*H/8;
#else
    const size_t screen_bytes=TRACKS*4*W*H*2;
#endif
    ESP_ERROR_CHECK((uintptr_t)screen_end-(uintptr_t)screens==screen_bytes?ESP_OK:ESP_ERR_INVALID_SIZE);
    gpio_config_t keys={.pin_bit_mask=(1ULL<<LEFT)|(1ULL<<CENTER)|(1ULL<<RIGHT),
        .mode=GPIO_MODE_INPUT,.pull_up_en=GPIO_PULLUP_ENABLE};
#ifdef LAB4_LCD_TEST
    keys.pin_bit_mask |= 1ULL<<GPIO_NUM_0;
#endif
    ESP_ERROR_CHECK(gpio_config(&keys));
    i2s_chan_handle_t tx;
    i2s_chan_config_t cfg=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO,I2S_ROLE_MASTER);
    cfg.dma_desc_num=6;
    cfg.auto_clear_after_cb=true;
    cfg.dma_frame_num=BLOCK;
    ESP_ERROR_CHECK(i2s_new_channel(&cfg,&tx,NULL));
    i2s_std_config_t audio={
        .clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(RATE),
        .slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO),
        .gpio_cfg={.mclk=I2S_GPIO_UNUSED,.bclk=AUDIO_BCLK,.ws=AUDIO_WS,.dout=AUDIO_DATA,.din=I2S_GPIO_UNUSED}};
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx,&audio));
    ESP_ERROR_CHECK(i2s_channel_enable(tx));
    updates=xQueueCreate(1,sizeof(Player));
    ESP_ERROR_CHECK(updates && xTaskCreate(display_task,"lcd",4096,NULL,3,NULL)==pdPASS?ESP_OK:ESP_ERR_NO_MEM);
    Player p={.volume=2};
    Controls controls={0};
    bool dirty=true;
#ifdef LAB4_LCD_TEST
    // One silent sweep after the color bars. Any button ends the sweep.
    int preview=0;
    int64_t next_page=esp_timer_get_time()+3600000;
#endif
    static int16_t samples[BLOCK*2];
    static Mp3Stream stream;
    vTaskPrioritySet(NULL,4);
    ESP_LOGI("Lab4","4 MP3s | %d Hz | BCLK=%d LRC=%d DIN=%d",RATE,AUDIO_BCLK,AUDIO_WS,AUDIO_DATA);
    for (;;) {
        unsigned mask=0;
        for (int i=0;i<3;i++) if (!gpio_get_level(buttons[i])) mask|=1u<<i;
        int64_t now=esp_timer_get_time();
#ifdef LAB4_LCD_TEST
        report_inputs(mask,now);
        if (mask) preview=TRACKS;
        if (preview<TRACKS && now>=next_page) {
            p.track=(++preview)%TRACKS;
            next_page=now+2000000;
            dirty=true;
        }
#endif
        dirty |= poll_keys(&controls,&p,mask,now/1000);
        if (dirty) {
            xQueueOverwrite(updates,&p);
            ESP_LOGI("Lab4","%s | %s | %s | volume %d%% %s",names[p.track],
                p.mixer?"Volume":"Playlist",p.playing?"Playing":"Stopped/paused",
                p.volume*10,p.muted?"Muted":"");
        }
        int result=render_audio(&stream,&p,tracks,samples);
        dirty=result!=0;
        if (result<0) ESP_LOGE("Lab4","%s MP3 decode error %d",names[p.track],result);
        else if (result>0) ESP_LOGI("Lab4","%s MP3 complete | %d ms | peak %d/32768",
                                     names[p.track],result,stream.peak);
        else if (p.playing && p.position==BLOCK) ESP_LOGI("Lab4","%s MP3 decoding",names[p.track]);
        size_t written;
        ESP_ERROR_CHECK(i2s_channel_write(tx,samples,sizeof samples,&written,1000));
        ESP_ERROR_CHECK(written==sizeof samples?ESP_OK:ESP_FAIL);
    }
}
