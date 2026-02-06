#ifndef OV2640_CAM_H
#define OV2640_CAM_H

#include "esp_camera.h"
#include "esp_err.h"

// --- 摄像头引脚定义 ---
// 1. 不需要 ESP32 控制的引脚 (设为 -1)
#define CAM_PIN_PWDN    -1  // 如果有接引脚，填对应GPIO，通常接地或由IO控制
#define CAM_PIN_RESET   -1  // 软件复位即可
#define CAM_PIN_XCLK    -1  // 时钟

// 2. I2C 控制引脚
#define CAM_PIN_SIOD    1  // SDA
#define CAM_PIN_SIOC    2  // SCL

// 3. 数据引脚 D0-D7
#define CAM_PIN_D7      18
#define CAM_PIN_D6      17
#define CAM_PIN_D5      16
#define CAM_PIN_D4      15
#define CAM_PIN_D3      14
#define CAM_PIN_D2      13 // 如果与 JTAG 冲突，可换其他
#define CAM_PIN_D1      12
#define CAM_PIN_D0      11

// 4. 同步信号
#define CAM_PIN_VSYNC   3   //
#define CAM_PIN_HREF    46  //
#define CAM_PIN_PCLK    8   //

// 5. 补光灯 (可在 app_main 单独控制，不通过 camera 驱动)
// #define CAM_PIN_FLASH 40

// 初始化摄像头
esp_err_t init_camera(void);

#endif