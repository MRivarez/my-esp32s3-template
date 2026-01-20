#include "rgb.h"
#include "led_strip.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "RGB_DRV";
static led_strip_handle_t led_strip;

// 1. 定义颜色映射结构体
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} color_rgb_value_t;

// 2. 颜色查找表 (注意：为了护眼，建议亮度不要设为 255)
static const color_rgb_value_t color_table[] = {
    [RGB_RED]    = {50, 0,  0},
    [RGB_ORANGE] = {50, 20, 0},
    [RGB_YELLOW] = {50, 50, 0},
    [RGB_GREEN]  = {0,  50, 0},
    [RGB_CYAN]   = {0,  50, 50},
    [RGB_BLUE]   = {0,  0,  50},
    [RGB_PURPLE] = {40, 0,  50},
    [RGB_OFF]    = {0,  0,  0},
};

// 3. RGB组件初始化
void rgb_init(void) {
    led_strip_config_t strip_config = {
        .strip_gpio_num = RGB_GPIO_PIN,
        .max_leds = RGB_LED_NUM,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB, // ESP-IDF 5.x v3.x API
        .led_model = LED_MODEL_WS2812,
        .flags.invert_out = false,
    };

    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
        .flags.with_dma = false,
    };

    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    led_strip_clear(led_strip);
    ESP_LOGI(TAG, "RGB驱动已就绪");
}

/**
 * @brief 显示指定颜色并维持一段时间
 * @param color 颜色枚举值值
 * @param duration_ms 持续时间（毫秒），若为0则不延时直接返回
 */
void rgb_show_color(rgb_color_t color, uint32_t duration_ms) {
    if (color >= RGB_COLOR_MAX) return;

    // 从表中获取 RGB 分量
    uint8_t r = color_table[color].r;
    uint8_t g = color_table[color].g;
    uint8_t b = color_table[color].b;

    // 设置硬件
    led_strip_set_pixel(led_strip, 0, r, g, b);
    led_strip_refresh(led_strip);

    // 如果设置了延时
    if (duration_ms > 0) {
        vTaskDelay(pdMS_TO_TICKS(duration_ms));
    }
}

void rgb_clear(void) {
    led_strip_clear(led_strip);
}