#include "wifi_app.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "mqtt_client.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_ota_ops.h"

static const char *TAG = "WIFI_APP";
static bool s_wifi_connected = false;
static esp_mqtt_client_handle_t s_client = NULL;

// --- OTA 任务 ---
void ota_task(void *pvParameter) {
    char *url = (char *)pvParameter;
    ESP_LOGI(TAG, "启动 OTA, URL: %s", url);
    mqtt_publish_status("OTA Downloading...");

    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 10000,
        .keep_alive_enable = true,
        // 如果是 HTTPS 需要证书，HTTP 则不需要
        .skip_cert_common_name_check = true, 
    };

    esp_https_ota_config_t ota_config = {
        .http_config = &config,
    };

    esp_err_t ret = esp_https_ota(&ota_config);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "OTA 成功! 重启中...");
        mqtt_publish_status("OTA Success! Rebooting...");
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    } else {
        ESP_LOGE(TAG, "OTA 失败: 0x%x", ret);
        mqtt_publish_status("OTA Failed!");
    }
    
    free(url);
    vTaskDelete(NULL);
}

// --- MQTT 事件处理 ---
static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    
    if (event_id == MQTT_EVENT_CONNECTED) {
        ESP_LOGI(TAG, "MQTT 已连接");
        esp_mqtt_client_subscribe(s_client, TOPIC_OTA_CMD, 0);
        mqtt_publish_status("Online: Waiting for OTA");
    } 
    else if (event_id == MQTT_EVENT_DATA) {
        if (strncmp(event->topic, TOPIC_OTA_CMD, event->topic_len) == 0) {
            // 获取 URL
            char *url = malloc(event->data_len + 1);
            memcpy(url, event->data, event->data_len);
            url[event->data_len] = '\0';
            
            ESP_LOGW(TAG, "收到升级指令: %s", url);
            xTaskCreate(ota_task, "ota_task", 8192, url, 5, NULL);
        }
    }
}

// --- WiFi 事件处理 ---
static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        s_wifi_connected = false;
        ESP_LOGI(TAG, "WiFi 断开，重连中...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "获取 IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_wifi_connected = true;
    }
}

void wifi_app_init(void) {
    // 1. 初始化 NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs_flash_init();
    }

    // 2. 初始化 WiFi
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL);

    wifi_config_t wifi_config = {
        .sta = { .ssid = WIFI_SSID, .password = WIFI_PASS },
    };
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();

    // 3. 初始化 MQTT
    esp_mqtt_client_config_t mqtt_cfg = { .broker.address.uri = MQTT_BROKER_URI };
    s_client = esp_mqtt_client_init(&mqtt_cfg);
    esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(s_client);
}

void mqtt_publish_status(const char *msg) {
    if (s_client && s_wifi_connected) {
        esp_mqtt_client_publish(s_client, TOPIC_STATUS, msg, 0, 0, 0);
    }
}

int is_wifi_connected(void) {
    return s_wifi_connected;
}