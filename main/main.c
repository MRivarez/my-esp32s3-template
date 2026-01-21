#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_log.h"

#include "esp_lcd_panel_ops.h"
#include "st7789v_lcd.h"
#include "font8x16.h"

// 定义颜色 (RGB565 格式)
#define COLOR_BLACK   0x0000
#define COLOR_BLUE    0x001F
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x07E0
#define COLOR_WHITE   0xFFFF
#define COLOR_GRAY    0x8410

// 颜色循环表
uint16_t bg_colors[] = {COLOR_BLUE, COLOR_RED, COLOR_GREEN, COLOR_GRAY, 0x03E0, 0xFDA0};

/**
 * @brief 在屏幕上显示字符串 (支持自定义背景色)
 */
void lcd_display_text(esp_lcd_panel_handle_t panel, uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg_color)
{
    // 为一个字符申请 DMA 内存 (8*16 像素 * 2字节)
    uint16_t *buffer = heap_caps_malloc(8 * 16 * 2, MALLOC_CAP_DMA);
    if (!buffer) return;

    // 预处理颜色大端序 (ST7789 驱动要求)，减少循环内的运算
    uint16_t color_be = (color << 8) | (color >> 8);
    uint16_t bg_color_be = (bg_color << 8) | (bg_color >> 8);

    while (*str != '\0')
    {
        uint8_t c = (uint8_t)(*str); // 强制转为无符号，防止乱码
        const uint8_t *bitmap = font8x16[c];

        for (int i = 0; i < 16; i++)
        {
            uint8_t row_data = bitmap[i];
            for (int j = 0; j < 8; j++)
            {
                // 从高位向低位扫描点阵
                buffer[i * 8 + j] = (row_data & (0x80 >> j)) ? color_be : bg_color_be;
            }
        }
        // 发送数据到屏幕
        esp_lcd_panel_draw_bitmap(panel, x, y, x + 8, y + 16, buffer);
        x += 8; // 字符间距
        str++;
    }
    heap_caps_free(buffer);
}

/**
 * @brief 全屏刷色函数 (算力消耗最小的清屏方式)
 */
void lcd_clear_screen(esp_lcd_panel_handle_t panel, uint16_t color)
{
    uint16_t line_color = (color << 8) | (color >> 8);
    // 申请一行宽度的缓冲区
    uint16_t *line_buf = heap_caps_malloc(240 * sizeof(uint16_t), MALLOC_CAP_DMA);
    if(!line_buf) return;

    for (int i = 0; i < 240; i++) line_buf[i] = line_color;

    // 逐行刷屏，确保从 0 刷到 320
    for (int y = 0; y < 320; y++) {
        esp_lcd_panel_draw_bitmap(panel, 0, y, 240, y + 1, line_buf);
    }
    heap_caps_free(line_buf);
}

// 绑定到Core1，专门负责屏幕刷新
void display_task(void *pvParameters)
{
    esp_lcd_panel_handle_t panel_handle = (esp_lcd_panel_handle_t)pvParameters;
    int color_idx = 0;
    char info_buf[32];

    while (1)
    {
        uint16_t current_bg = bg_colors[color_idx];

        // 1. 切换背景色 (清屏)
        lcd_clear_screen(panel_handle, current_bg);

        // 2. 叠加文字显示（文字前后各加一个空格！！！！！！！！）
        lcd_display_text(panel_handle, 40, 100, " ESP32-S3 N16R8 ", COLOR_WHITE, current_bg);
        
        sprintf(info_buf, " BG COLOR: 0x%04X ", current_bg);
        lcd_display_text(panel_handle, 40, 130, info_buf, COLOR_WHITE, current_bg);
        
        lcd_display_text(panel_handle, 40, 160, " Running on Core 1 ", COLOR_GREEN, current_bg);

        // 3. 准备下一次循环
        color_idx = (color_idx + 1) % (sizeof(bg_colors) / sizeof(uint16_t));
        
        // 延时 1 秒
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    /* Print chip information */
    esp_chip_info_t chip_info;
    uint32_t flash_size;
    esp_chip_info(&chip_info);
    printf("This is %s chip with %d CPU core(s), %s%s%s%s, ",
           CONFIG_IDF_TARGET,
           chip_info.cores,
           (chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi/" : "",
           (chip_info.features & CHIP_FEATURE_BT) ? "BT" : "",
           (chip_info.features & CHIP_FEATURE_BLE) ? "BLE" : "",
           (chip_info.features & CHIP_FEATURE_IEEE802154) ? ", 802.15.4 (Zigbee/Thread)" : "");

    unsigned major_rev = chip_info.revision / 100;
    unsigned minor_rev = chip_info.revision % 100;
    printf("silicon revision v%d.%d, ", major_rev, minor_rev);
    if(esp_flash_get_size(NULL, &flash_size) != ESP_OK)
    {
        printf("Get flash size failed");
        return;
    }

    printf("%" PRIu32 "MB %s flash\n", flash_size / (uint32_t)(1024 * 1024),
           (chip_info.features & CHIP_FEATURE_EMB_FLASH) ? "embedded" : "external");

    printf("Minimum free heap size: %" PRIu32 " bytes\n", esp_get_minimum_free_heap_size());

    esp_lcd_panel_handle_t panel_handle = NULL;

    // 1. 初始化 LCD
    lcd_st7789_init(&panel_handle);

    // 2. 创建显示任务，固定在核心 1 (Core 1)
    xTaskCreatePinnedToCore(
        display_task,       // 任务函数
        "DisplayTask",      // 任务名
        4096,               // 栈大小
        (void*)panel_handle,// 传入 LCD 句柄
        5,                  // 优先级 (UI 任务优先级建议高一些)
        NULL,               // 任务句柄
        1                   // 固定在 Core 1
    );
}
