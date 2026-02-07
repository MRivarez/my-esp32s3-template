#include "st7789v_lcd.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "ST7789_DRV";

void lcd_st7789_init(esp_lcd_panel_handle_t *panel_handle, esp_lcd_panel_io_handle_t *io_handle) {
    // 1. 初始化 SPI 总线
    spi_bus_config_t buscfg = {
        .sclk_io_num = LCD_PIN_SCL,
        .mosi_io_num = LCD_PIN_SDA,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * 40 * sizeof(uint16_t), // 缓存大小
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    // 2. 配置 SPI 面板 IO
    esp_lcd_panel_io_handle_t local_io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = LCD_PIN_DC,
        .cs_gpio_num = LCD_PIN_CS,
        .pclk_hz = 80 * 1000 * 1000, // 80MHz 频率
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &local_io_handle));

    *io_handle = local_io_handle; // 传回给外部

    // 3. 实例化 ST7789 控制器
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_PIN_RES,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16, // RGB565
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(local_io_handle, &panel_config, panel_handle));

    // 4. 执行硬件初始化序列
    ESP_ERROR_CHECK(esp_lcd_panel_reset(*panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(*panel_handle));
    
    // 根据屏幕特性：设置颜色反转和坐标偏移（如有黑边需调整此处）
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(*panel_handle, true));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(*panel_handle, true));

    // 5. 初始化并开启背光
    gpio_config_t bk_conf = {
        .pin_bit_mask = (1ULL << LCD_PIN_BL),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&bk_conf);
    gpio_set_level(LCD_PIN_BL, 1); // 点亮

    ESP_LOGI(TAG, "ST7789V LCD屏幕驱动初始化成功");
}

// 简单的全屏填充函数
void lcd_fill_screen(esp_lcd_panel_handle_t panel, uint16_t color) {
    uint16_t *line_buffer = malloc(LCD_H_RES * sizeof(uint16_t));
    // SPI 是大端传输，RGB565 需要交换字节序
    uint16_t swp_color = (color >> 8) | (color << 8);
    for (int i = 0; i < LCD_H_RES; i++) line_buffer[i] = swp_color;

    for (int y = 0; y < LCD_V_RES; y++) {
        esp_lcd_panel_draw_bitmap(panel, 0, y, LCD_H_RES, y + 1, line_buffer);
    }
    free(line_buffer);
}