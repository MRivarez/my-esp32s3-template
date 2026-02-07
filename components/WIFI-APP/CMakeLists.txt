idf_component_register(
    SRCS "wifi_app.c"
    INCLUDE_DIRS "."
    REQUIRES esp_wifi esp_event nvs_flash esp_netif mqtt esp_http_client esp_https_ota app_update
)