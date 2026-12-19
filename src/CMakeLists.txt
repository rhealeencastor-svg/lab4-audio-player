idf_component_register(SRCS "main.c" "mp3_player.c" "assets.S" INCLUDE_DIRS "../include"
    PRIV_REQUIRES esp-libhelix-mp3
    REQUIRES esp_driver_gpio esp_driver_i2s esp_driver_spi esp_lcd esp_timer)
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
