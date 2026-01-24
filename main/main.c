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
#include "esp_lvgl_port.h"

static const char *TAG = "MAIN_APP";

// LVGL 句柄
lv_display_t *lvgl_disp = NULL;

/**
 * @brief AI 逻辑任务 (运行在 Core 0)
 */
void ai_processing_task(void *arg) {
    ESP_LOGI(TAG, "AI 任务启动，运行在核心: %d", xPortGetCoreID());
    
    while (1) {
        // 1. 获取摄像头图像 (此处为伪代码)
        // camera_fb_t *fb = esp_camera_fb_get();
        
        // 2. 执行 AI 坐姿模型推理
        // bool posture_ok = run_ai_inference(fb->buf);
        
        // 3. 将 AI 结果反馈给 UI
        if (lvgl_port_lock(0)) {
            lvgl_port_unlock();
        }
        
        // esp_camera_fb_return(fb);
        vTaskDelay(pdMS_TO_TICKS(100)); // 控制 AI 检测频率，例如 10Hz
    }
}

/**
 * @brief LVGL 刷新任务 (运行在 Core 1)
 */
void lvgl_ui_task(void *arg) {
    ESP_LOGI(TAG, "LVGL UI 任务启动，运行在核心: %d", xPortGetCoreID());
    
    // LVGL UI 初始化，所有的 LVGL 操作必须放在 lock/unlock 之间，确保线程安全
    if (lvgl_port_lock(0)) {
        // 创建一个背景容器
        lv_obj_t *screen = lv_screen_active();
        lv_obj_set_style_bg_color(screen, lv_palette_main(LV_PALETTE_DEEP_PURPLE), 0);
        
        // 创建一个标题标签
        lv_obj_t * label = lv_label_create(screen);
        // 设置中文字体
        lv_obj_set_style_text_font(label, &lv_font_source_han_sans_sc_16_cjk, 0);
        lv_label_set_text(label, "XX智能桌宠\nReady!");
        lv_obj_set_style_text_color(label, lv_color_white(), 0);
        lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);
        
        lvgl_port_unlock();
    }

    while (1) {
        // LVGL 的主要任务由 esp_lvgl_port 组件创建的内部任务处理
        // 这里的任务可以用来处理 UI 事件监听或简单的动画更新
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

    // 1. 初始化底层屏幕驱动
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_io_handle_t io_handle = NULL; 
    lcd_st7789_init(&panel_handle, &io_handle); 

    ESP_LOGI(TAG, "初始化 LVGL 端口...");

    // 2. 配置 LVGL 端口参数
    lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();

    // 3.修改 LVGL 任务优先级和核心
    lvgl_cfg.task_priority = 5;
    lvgl_cfg.task_stack = 4096 * 2;
    lvgl_cfg.task_affinity = 1; // 锁定 LVGL 渲染任务到 Core 1
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));

    // 3. 将屏幕添加到 LVGL
    lvgl_port_display_cfg_t disp_cfg = {0}; // 先全部初始化为0
    disp_cfg.io_handle = io_handle;
    disp_cfg.panel_handle = panel_handle;
    disp_cfg.buffer_size = LCD_H_RES * 100; // 缓冲区大小（像素数）
    disp_cfg.double_buffer = true;         // N16R8 内存充足，开启双缓冲
    disp_cfg.hres = LCD_H_RES;             // 你头文件定义的是 240
    disp_cfg.vres = LCD_V_RES;             // 你头文件定义的是 320
    disp_cfg.monochrome = false;
    disp_cfg.color_format = LV_COLOR_FORMAT_RGB565;
    
    /* 修正 Rotation 赋值 */
    // 这里的配置必须与在 st7789v_lcd.c 里的硬件初始化保持一致
    // 如果没有在驱动里调用 esp_lcd_panel_swap_xy 等函数，这里全设为 false 即可
    disp_cfg.rotation.swap_xy = false;
    disp_cfg.rotation.mirror_x = false;
    disp_cfg.rotation.mirror_y = false;

    // 设置 Flags (位域赋值)
    disp_cfg.flags.buff_dma = 1;      // 使用 DMA
    disp_cfg.flags.buff_spiram = 1;   // N16R8 必须利用 PSRAM
    // 关于 swap_bytes: 
    // ST7789 经 SPI 接收 16位颜色时通常需要大端序 (MSB first)。
    // 如果你发现屏幕颜色发青或发红（色彩颠倒），请将此处设为 1。
    disp_cfg.flags.swap_bytes = 1;
    lvgl_disp = lvgl_port_add_disp(&disp_cfg); // 添加到LVGL管理器

    // --- 增加空指针检查 ---
    if (lvgl_disp == NULL) {
        ESP_LOGE(TAG, "LVGL 显示设备添加失败！请检查 PSRAM 配置。");
        return; // 终止初始化，防止崩溃
    }

    // 4. 设置屏幕旋转 (如果屏幕是横屏)、颜色反转
    // lv_display_set_rotation(lvgl_disp, LV_DISPLAY_ROTATION_90);
    esp_lcd_panel_invert_color(panel_handle, true);//（颜色不正常则开启）

    ESP_LOGI(TAG, "LVGL部署成功，开始绘制 LVGL UI...");


    // 5. 创建 AI 识别任务，锁定到 Core 0
    xTaskCreatePinnedToCore(ai_processing_task, "AI_Task", 4096 * 4, NULL, 5, NULL, 0);

    // 6. 创建 LVGL UI 辅助逻辑任务，锁定到 Core 1
    xTaskCreatePinnedToCore(lvgl_ui_task, "UI_Task", 4096 * 2, NULL, 4, NULL, 1);
}
