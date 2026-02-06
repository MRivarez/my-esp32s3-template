在项目根目录（04_ov2640_cam 下）打开终端，运行：

```Bash
idf.py add-dependency "lvgl/lvgl^9.2.2"
idf.py add-dependency "espressif/esp_lvgl_port^2.3.1"
idf.py add-dependency "espressif/esp32-camera^2.0"
# 用于软解码 JPEG
espressif/esp_jpeg: "^1.0.0"
```