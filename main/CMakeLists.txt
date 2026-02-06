idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES ST7789V-LCD OV2640-CAM  esp_lvgl_port esp_timer driver esp_jpeg
)