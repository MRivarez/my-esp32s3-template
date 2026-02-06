#include "ov2640_cam.h"
#include "esp_log.h"
#include "esp_system.h"

static const char *TAG = "CAM_DRV";

esp_err_t init_camera(void) {
    camera_config_t config;

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;

    config.pin_d0 = CAM_PIN_D0;
    config.pin_d1 = CAM_PIN_D1;
    config.pin_d2 = CAM_PIN_D2;
    config.pin_d3 = CAM_PIN_D3;
    config.pin_d4 = CAM_PIN_D4;
    config.pin_d5 = CAM_PIN_D5;
    config.pin_d6 = CAM_PIN_D6;
    config.pin_d7 = CAM_PIN_D7;
    
    config.pin_xclk = CAM_PIN_XCLK;   // -1
    config.pin_pwdn = CAM_PIN_PWDN;   // -1
    config.pin_reset = CAM_PIN_RESET; // -1

    config.pin_pclk = CAM_PIN_PCLK;
    config.pin_vsync = CAM_PIN_VSYNC;
    config.pin_href = CAM_PIN_HREF;
    config.pin_sccb_sda = CAM_PIN_SIOD;
    config.pin_sccb_scl = CAM_PIN_SIOC;

    config.xclk_freq_hz = 20000000; // XCLK 频率设置
    config.frame_size = FRAMESIZE_240X240; // 或者 FRAMESIZE_QVGA (320x240)
    config.pixel_format = PIXFORMAT_JPEG; // 直接输出 RGB565 用于 LVGL 显示
    // config.pixel_format = FRAMESIZE_HQVGA; // 先用小分辨率确保留显示，成功后再改回 240x240
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location = CAMERA_FB_IN_PSRAM; // N16R8 必须放在 PSRAM
    config.jpeg_quality = 12; // RGB 模式下此参数无效，但保留
    config.fb_count = 2; // 双缓冲

    // 初始化摄像头
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "摄像头初始化失败: 0x%x", err);
        return err;
    }

    // 翻转摄像头图像（如果画面倒了，修改0或1）
    sensor_t *s = esp_camera_sensor_get();
    if (s) {
        s->set_vflip(s, 1); // 垂直翻转
        s->set_hmirror(s, 0); // 水平镜像
        
        // 解决“偏灰”核心：增加饱和度 (范围 -2 到 2)
        s->set_saturation(s, 2);  // 设为 2，色彩会鲜艳很多

        // 增加对比度 (范围 -2 到 2)
        s->set_contrast(s, 1);    // 设为 1，黑白分明，画面通透

        // 开启自动白平衡 (AWB) 和 自动增益 (AGC)
        s->set_whitebal(s, 1);    // 开启白平衡
        s->set_awb_gain(s, 1);    // 开启白平衡增益
        s->set_wb_mode(s, 0);     // 0 = Auto

        // (可选) 如果太暗，可以稍微提一点亮度
        s->set_brightness(s, 1); 
    }

    ESP_LOGI(TAG, "OV2640 传感器参数已优化 (色彩增强)");

    ESP_LOGI(TAG, "摄像头初始化成功！");
    return ESP_OK;
}