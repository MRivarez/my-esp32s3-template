idf_component_register(
    SRCS "ov2640_cam.c"
    INCLUDE_DIRS "."
    REQUIRES esp32-camera driver esp_timer
)