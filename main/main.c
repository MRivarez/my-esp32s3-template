#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

// 引入驱动
#include "st7789v_lcd.h"
#include "ov2640_cam.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

// 引入 JPEG 解码库
#include "jpeg_decoder.h"

static const char *TAG = "MAIN";

lv_display_t *lvgl_disp = NULL;
lv_obj_t *camera_img_obj = NULL; // 用于显示摄像头的 LVGL Image 对象
lv_image_dsc_t camera_img_dsc = {0}; // 定义图像描述符

// 申请内存用于存放解码后的 RGB565 数据
// 使用两个缓冲区，解决闪烁和撕裂问题
uint8_t *decode_buf_1 = NULL;
uint8_t *decode_buf_2 = NULL;
uint8_t *current_writing_buf = NULL; // 当前正在写入的 Buffer

/**
 * @brief 摄像头采集与刷新任务 (Core 0)
 * 流程: 获取帧 -> 更新 LVGL 指针 -> 刷新 UI -> 释放帧
 */
void camera_task(void *arg) {
    
    // 1. 在 PSRAM 中申请两块 240x240 的内存
    // 每块大小 115200 字节
    decode_buf_1 = (uint8_t *)heap_caps_malloc(240 * 240 * 2, MALLOC_CAP_SPIRAM);
    decode_buf_2 = (uint8_t *)heap_caps_malloc(240 * 240 * 2, MALLOC_CAP_SPIRAM);
    if (!decode_buf_1 || !decode_buf_2) {
        ESP_LOGE(TAG, "内存不足，无法分配双缓冲！");
        vTaskDelete(NULL);
    }
    // 初始状态：正在往 buf_1 写
    current_writing_buf = decode_buf_1;

    // 2. 预先配置图像描述符，匹配摄像头的尺寸
    camera_img_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    camera_img_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    camera_img_dsc.header.flags = 0; // 默认无标志
    camera_img_dsc.header.w = 240;   // 宽度
    camera_img_dsc.header.h = 240;   // 高度
    camera_img_dsc.header.stride = 240 * 2; // 步幅 (宽度 * 字节/像素)
    camera_img_dsc.data_size = 240 * 240 * 2;// 数据大小
    camera_img_dsc.data = decode_buf_2; // 初始显示 buf_2
    ESP_LOGI(TAG, "摄像头任务启动 (JPEG 软解模式)");

    // 3. 初始化 JPEG 解码器配置
    esp_jpeg_image_cfg_t jpeg_cfg = {
        .out_format = JPEG_IMAGE_FORMAT_RGB565, // 直接让解码器输出 RGB565
        .out_scale = JPEG_IMAGE_SCALE_0,
        .flags = {
            .swap_color_bytes = 0, // ！！！控制颜色反 如果颜色还是反的(人脸发蓝)，改成 0
        }
    };
    esp_jpeg_image_output_t outimg;
    ESP_LOGI(TAG, "任务启动: JPEG流 -> CPU软解 -> LVGL双缓冲");

    while (1) {
        // 1. 获取一帧图像
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
            ESP_LOGW(TAG, "获取图像失败");
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        // 2. 解码 JPEG
        if (fb->format == PIXFORMAT_JPEG) {
            jpeg_cfg.indata = (uint8_t *)fb->buf;
            jpeg_cfg.indata_size = fb->len;
            jpeg_cfg.outbuf = current_writing_buf; // 解码直接写入显示缓存
            jpeg_cfg.outbuf_size = 240 * 240 * 2;

            esp_err_t ret = esp_jpeg_decode(&jpeg_cfg, &outimg);

            esp_camera_fb_return(fb); // 尽早释放摄像头 FB
            
            if (ret == ESP_OK) {
                // 3. 更新 LVGL (线程安全)
                if (lvgl_port_lock(0)) {
                    if (camera_img_obj) {
                        // 让 LVGL 指向刚才写好的那个 buffer
                        camera_img_dsc.data = current_writing_buf;
                        
                        // 设置图片源
                        lv_image_set_src(camera_img_obj, &camera_img_dsc);
                        
                        // 160x120 -> 320x240 (会超出一点点屏幕，或者正好填满)
                        // LVGL v9 缩放 API: 256 是 1倍，512 是 2倍
                        // lv_image_set_scale(camera_img_obj, 256);
                        // lv_image_set_scale(camera_img_obj, 384); // 384 = 1.5倍 (240x180)，正好填满宽度
                        // 或者 2倍：
                        // lv_image_set_scale(camera_img_obj, 512);

                        // 标记重绘 (LVGL v9 API)
                        lv_obj_invalidate(camera_img_obj);
                    }
                    lvgl_port_unlock();

                    // 交换缓冲区指针
                    current_writing_buf = (current_writing_buf == decode_buf_1) ? decode_buf_2 : decode_buf_1;
                }
            } else {
                ESP_LOGW(TAG, "JPEG 解码失败: %d", ret);
            }
        } else {
            esp_camera_fb_return(fb);
        }

        // 3. 在这里不能立刻 return fb，因为 LVGL 渲染是异步的（或者在另一个任务）
        // 但由于开启了双缓冲 (fb_count=2)，且 LVGL 刷新通常很快，
        // 简单处理：让出一点时间给 LVGL 渲染，然后释放。
        // *更严谨的做法* 是 copy 数据到独立的 buffer，但在 N16R8 上为了速度，直接用指针。
        
        // 强制等待 LVGL 渲染完成可能比较复杂，这里做一个简单的延时，
        // 确保 LVGL UI 任务有机会读取数据。
        vTaskDelay(pdMS_TO_TICKS(30));  // ~30-40 FPS
    }
}

/**
 * @brief 构建UI界面
 */
void ui_init() {
    if (lvgl_port_lock(0)) {
        lv_obj_t *screen = lv_screen_active();
        lv_obj_set_style_bg_color(screen, lv_color_black(), 0);

        // 创建 Image 对象
        camera_img_obj = lv_image_create(screen);
        lv_obj_align(camera_img_obj, LV_ALIGN_TOP_MID, 0, 0); // 顶部居中
        
        // 创建一个覆盖在上面的 Label
        lv_obj_t *label = lv_label_create(screen);
        lv_label_set_text(label, "ESP32-S3 Camera\nLive Stream");
        lv_obj_set_style_text_color(label, lv_color_white(), 0);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
        lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -10); // 底部居中

        lvgl_port_unlock();
    }
}

void app_main(void)
{
    // 1. 初始化 LCD
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_panel_io_handle_t io_handle = NULL; 
    lcd_st7789_init(&panel_handle, &io_handle); 

    // 2. 初始化 LVGL
    lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    lvgl_cfg.task_affinity = 1; // UI 跑在 Core 1
    lvgl_cfg.task_stack = 6144;
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));

    // 3. 添加显示设备到 LVGL
    lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io_handle,
        .panel_handle = panel_handle,
        .buffer_size = LCD_H_RES * 50, // 缓冲区大小
        .double_buffer = true,
        .hres = LCD_H_RES,
        .vres = LCD_V_RES,
        .monochrome = false,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {
            .buff_dma = 1,
            .buff_spiram = 1, // 显存放 PSRAM
            .swap_bytes = 1,  // 字节交换，颜色反了则改为0
        }
    };
    lvgl_disp = lvgl_port_add_disp(&disp_cfg);

    // 4. 摄像头初始化
    if (init_camera() == ESP_OK) {
        ESP_LOGI(TAG, "摄像头初始化成功");
        
        // 5. 启动 UI
        ui_init();

        // 6.启动摄像头采集任务 (Core 0, 优先级稍低以避免饿死 Wifi/BT 如果有的话)
        xTaskCreatePinnedToCore(camera_task, "Cam_Task", 10240, NULL, 5, NULL, 0);
        
    } else {
        ESP_LOGE(TAG, "摄像头初始化失败! 请检查接线");
        // 若摄像头失败，显示一行字提示
        if (lvgl_port_lock(0)) {
            lv_obj_t *label = lv_label_create(lv_screen_active());
            lv_label_set_text(label, "Camera Init Failed!");
            lv_obj_set_style_text_color(label, lv_color_make(255, 0, 0), 0);
            lv_obj_center(label);
            lvgl_port_unlock();
        }
    }
    
    ESP_LOGI(TAG, "系统运行中...");
}