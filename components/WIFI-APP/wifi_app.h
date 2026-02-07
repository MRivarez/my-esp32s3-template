#ifndef WIFI_MQTT_H
#define WIFI_MQTT_H

#include "esp_err.h"

// ================= 配置区 =================
#define WIFI_SSID      "GURID 9634" // 热点名称
#define WIFI_PASS      "93#7t4J1"   // 热点密码

// “云端”的IP
#define MQTT_BROKER_URI "mqtt://test.mosquitto.org:1883" 

// 测试用的 Topic
#define TOPIC_TEST_UP   "/pet/test/upload"   // ESP32 发给云端
#define TOPIC_TEST_DOWN "/pet/test/command"  // 云端发给 ESP32
#define TOPIC_OTA_CMD   "/myserver/ota/start"    // 接收 OTA 指令
#define TOPIC_STATUS    "/myserver/device/status"// 发送设备状态

/**
 * @brief 初始化 WiFi 和 MQTT
 * @param cb 收到消息时的回调函数
 */
void wifi_app_init(void);

/**
 * @brief 发送文本消息到云端
 */
void mqtt_publish_status(const char *msg);

/**
 * @brief 检查 WiFi 是否已连接
 */
int is_wifi_connected(void);

#endif