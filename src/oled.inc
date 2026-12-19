// WROOM: 4-wire SPI, 128 x 64 monochrome OLED, page addressing.
enum { W=128,H=64 };
static spi_device_handle_t oled;
static void oled_write(bool data, const uint8_t *bytes, size_t count) {
    ESP_ERROR_CHECK(gpio_set_level(TFT_DC,data));
    spi_transaction_t t={.length=count*8,.tx_buffer=bytes};
    ESP_ERROR_CHECK(spi_device_polling_transmit(oled,&t));
}

static void display_task(void *arg) {
    spi_bus_config_t bus={.mosi_io_num=TFT_MOSI,.miso_io_num=-1,.sclk_io_num=TFT_CLK,
        .quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=W};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO));
    spi_device_interface_config_t dev={.clock_speed_hz=1000000,.mode=0,
        .spics_io_num=TFT_CS,.queue_size=1};
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST,&dev,&oled));
    gpio_config_t pins={.pin_bit_mask=(1ULL<<TFT_DC)|(1ULL<<TFT_RST),.mode=GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&pins));
    gpio_set_level(TFT_RST,0);
    vTaskDelay(pdMS_TO_TICKS(50));
    gpio_set_level(TFT_RST,1);
    vTaskDelay(pdMS_TO_TICKS(120));
    const uint8_t init[]={0xae,0xd5,0x80,0xa8,0x3f,0xd3,0,0x40,
#ifdef LAB4_SH1106
        0xad,0x8b,
#else
        0x8d,0x14,0x20,0x02,
#endif
        0xa1,0xc8,0xda,0x12,0x81,0x80,0xd9,0xf1,0xdb,0x40,0xa4,0xa6,0xaf};
    oled_write(false,init,sizeof init);
    Player p;
    static DMA_ATTR uint8_t frame[1024];
    while (xQueueReceive(updates,&p,portMAX_DELAY)) {
        int index=8*p.track+4*p.mixer+2*p.playing+p.muted;
        memcpy(frame,screens+index*sizeof frame,sizeof frame);
        for(int j=0;j<10;j++) for(int x=0;x<5;x++) for(int y=36;y<=42;y++) {
            if ((j<p.volume && !p.muted) || x==0 || x==4 || y==36 || y==42)
                frame[(y/8)*128+51+7*j+x]|=1u<<(y%8);
        }
        if (p.pressed) {
            // Invert the selected control on monochrome displays.
            int first = p.pressed == KEY_LEFT ? 12 : p.pressed == KEY_CENTER ? 33 : 95;
            int end = p.pressed == KEY_LEFT ? 33 : p.pressed == KEY_CENTER ? 95 : 116;
            for (int x = first; x < end; ++x) {
                frame[6*W+x] ^= 0xfc;
                frame[7*W+x] ^= 0x7f;
            }
        }
        for(int i=0;i<8;i++){
#ifdef LAB4_SH1106
            const uint8_t col=2;
#else
            const uint8_t col=0;
#endif
            const uint8_t pos[]={0xb0+i,col,0x10};
            oled_write(false,pos,sizeof pos);
            oled_write(true,frame+128*i,128);
        }
        ESP_LOGI("Lab4","OLED SPI frame sent: %s",names[p.track]);
    }
}
