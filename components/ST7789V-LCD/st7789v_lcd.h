#ifndef ST7789V_LCD_H
#define ST7789V_LCD_H

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"

// LCD 引脚定义
#define LCD_HOST        SPI2_HOST
#define LCD_PIN_SCL     7   // SPI 时钟
#define LCD_PIN_SDA     6   // SPI 数据 (MOSI)
#define LCD_PIN_CS      5   // 片选
#define LCD_PIN_DC      4   // 命令/数据切换
#define LCD_PIN_RES     48  // 复位 (选在 S3 后端高位 IO)
#define LCD_PIN_BL      47  // 背光 (选在 S3 后端高位 IO)

// 2.0寸屏分辨率为 240x320
#define LCD_H_RES       240
#define LCD_V_RES       320

// 函数接口
void lcd_st7789_init(esp_lcd_panel_handle_t *panel_handle, esp_lcd_panel_io_handle_t *io_handle);// 更新函数声明，增加 io_handle 参数
void lcd_fill_screen(esp_lcd_panel_handle_t panel, uint16_t color);

#endif