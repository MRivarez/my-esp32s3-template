idf_component_register(
    SRCS "main.c"
    PRIV_REQUIRES ST7789V-LCD spi_flash
    INCLUDE_DIRS "."
)
