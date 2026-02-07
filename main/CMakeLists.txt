idf_component_register(
    SRCS "main.c"
    PRIV_REQUIRES spi_flash ST7789V-LCD WIFI-APP esp_lvgl_port
    INCLUDE_DIRS ""
)
