#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_head_cap.h"

static const char *TAG = "TEMPLATE";

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32S3-N16R8模板成功启动！")

    // 打印PSRAM和SRAM状态
    size_t psram_size = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    size_t sram_size = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);

    ESP_LOGI(TAG, "外部PSRAM可用大小： %d 字节（约%.2f MB）, psram_size, psram_size / 1024.0 / 1024.0");
    ESP_LOGI(TAG, "内部SRAM可用大小： %d 字节", sram_size);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}