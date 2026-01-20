#ifndef RGB_H
#define RGB_H

#include <stdint.h>

// 1. 定义 GPIO 48 和灯珠数量
#define RGB_GPIO_PIN 48
#define RGB_LED_NUM  1

// 2. 定义颜色枚举
typedef enum {
    RGB_RED = 0,
    RGB_ORANGE,
    RGB_YELLOW,
    RGB_GREEN,
    RGB_CYAN,
    RGB_BLUE,
    RGB_PURPLE,
    RGB_OFF,      // 熄灭状态
    RGB_COLOR_MAX
} rgb_color_t;

// 3. 函数接口声明
void rgb_init(void);
// 函数名建议：rgb_show_color (显示颜色并持续指定毫秒)
void rgb_show_color(rgb_color_t color, uint32_t duration_ms);
void rgb_clear(void);

#endif