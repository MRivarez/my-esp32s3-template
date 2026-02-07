#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

// 引入组件
#include "st7789v_lcd.h"
#include "wifi_app.h"

static const char *TAG = "MAIN";

// 🔥 每次编译 OTA 固件时，修改这里的版本号来验证 OTA 是否成功
#define APP_VERSION  "v1.0" 
// #define APP_VERSION  "v2.0"

// UI 对象句柄
lv_obj_t *lbl_title;   // 标题
lv_obj_t *lbl_version; // 版本号
lv_obj_t *lbl_status;  // 运行状态

/**
 * @brief 初始化 UI 界面
 * 创建一个专业的黑色背景信息屏
 */
void ui_init() {
    if (lvgl_port_lock(0)) {
        lv_obj_t *scr = lv_screen_active();
        // 背景设为纯黑
        lv_obj_set_style_bg_color(scr, lv_color_black(), 0);

        // 1. 顶部标题 "SYSTEM MONITOR"
        lbl_title = lv_label_create(scr);
        lv_label_set_text(lbl_title, "SYSTEM MONITOR");
        lv_obj_set_style_text_color(lbl_title, lv_palette_main(LV_PALETTE_ORANGE), 0);
        lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_20, 0); // 用大字体
        lv_obj_align(lbl_title, LV_ALIGN_TOP_MID, 0, 20);

        // 2. 版本信息 "Current Ver: v1.0"
        lbl_version = lv_label_create(scr);
        // 先显示初始化文本
        lv_label_set_text_fmt(lbl_version, "Current Ver: %s", APP_VERSION);
        lv_obj_set_style_text_color(lbl_version, lv_color_white(), 0);
        lv_obj_set_style_text_font(lbl_version, &lv_font_montserrat_16, 0); // 中等字体
        lv_obj_align(lbl_version, LV_ALIGN_CENTER, 0, -10);

        // 3. 底部状态 "Check: Waiting..."
        lbl_status = lv_label_create(scr);
        lv_label_set_text(lbl_status, "Network: Connecting...");
        lv_obj_set_style_text_color(lbl_status, lv_palette_main(LV_PALETTE_GREY), 0);
        lv_obj_set_style_text_font(lbl_status, &lv_font_montserrat_14, 0); // 小字体
        lv_obj_align(lbl_status, LV_ALIGN_BOTTOM_MID, 0, -40);

        lvgl_port_unlock();
    }
}

/**
 * @brief 更新 UI 状态 (线程安全)
 */
void update_ui_status(const char* status_text, bool is_connected) {
    if (lvgl_port_lock(0)) {
        lv_label_set_text(lbl_status, status_text);
        
        if (is_connected) {
            // 连网后显示绿色
            lv_obj_set_style_text_color(lbl_status, lv_palette_main(LV_PALETTE_GREEN), 0);
        } else {
            // 断网显示灰色/红色
            lv_obj_set_style_text_color(lbl_status, lv_palette_main(LV_PALETTE_RED), 0);
        }
        lvgl_port_unlock();
    }
}

void app_main(void) {
    // 1. 初始化 LCD 屏幕
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_io_handle_t io_handle = NULL;
    lcd_st7789_init(&panel_handle, &io_handle);

    // 2. 初始化 LVGL 图形库
    lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    lvgl_cfg.task_affinity = 1; // 锁定在 Core 1 运行 UI
    lvgl_port_init(&lvgl_cfg);

    lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io_handle,
        .panel_handle = panel_handle,
        .buffer_size = LCD_H_RES * 50,
        .double_buffer = true,
        .hres = LCD_H_RES,
        .vres = LCD_V_RES,
        .monochrome = false,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = { .buff_dma = 1, .buff_spiram = 1, .swap_bytes = 1 }
    };
    lvgl_port_add_disp(&disp_cfg);

    // 3. 构建 UI 界面
    ui_init();

    // 4. 初始化网络 (WiFi + MQTT + OTA)
    wifi_app_init();

    ESP_LOGI(TAG, "系统启动完成，当前版本: %s", APP_VERSION);

    // 5. 主循环：状态监测与上报
    char mqtt_msg[128];
    int check_count = 0;

    while (1) {
        // 检查 WiFi 状态
        if (is_wifi_connected()) {
            // A. 更新屏幕状态
            update_ui_status("State: Online (Monitoring)", true);

            // B. 准备 MQTT 消息
            // 格式: {"ver": "v1.0", "status": "active", "uptime": 123}
            snprintf(mqtt_msg, sizeof(mqtt_msg), 
                     "{\"ver\": \"%s\", \"status\": \"active\", \"check_id\": %d}", 
                     APP_VERSION, ++check_count);
            
            // C. 发送消息
            mqtt_publish_status(mqtt_msg);
            ESP_LOGI(TAG, "状态上报: %s", mqtt_msg);
        } else {
            // 断网状态
            update_ui_status("State: WiFi Disconnected", false);
            ESP_LOGW(TAG, "等待网络连接...");
        }

        // 每 5 秒检测一次
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}