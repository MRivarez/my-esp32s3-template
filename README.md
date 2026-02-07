# ESP32-S3-N16R8 高性能开发模板

本仓库是为 **ESP32-S3-N16R8** (16MB Flash / 8MB Octal PSRAM) 定制的极简 ESP-IDF 开发模板，已预设好内存映射、分区表及双核任务架构。

## 🌟 硬件配置
- **硬件预设**：通过 `sdkconfig.defaults` 自动配置 16MB Flash（DIO模式） 和 8MB PSRAM（Octal模式）。
- **内存优化**：开启了 64KB Data Cache，优化了大容量内存访问速度。
- **分区表**：预设 16MB 全容量分区，支持大型固件和文件系统存储以及分区内容在线升级。
- **引脚安全**：已通过文档验证，避开了所有内部叠封引脚。


## 📂目录结构
- `main/`：存放双核业务逻辑代码。
- `components/`：存放独立驱动模块。
- `sdkconfig.defaults`：存放N16R8专用的高性能配置参数

## 📊 分区表配置 (`partitions.csv`)

为了支持 **16MB Flash** 以及后续的 **OTA 升级** 和 **AI 模型存储**，项目使用了自定义分区表（优化版）：

```csv
# Name,   Type, SubType, Offset,  Size, Flags
nvs,      data, nvs,     ,        0x4000,
otadata,  data, ota,     ,        0x2000,
phy_init, data, phy,     ,        0x1000,
# 两个 4MB 的程序分区，预留充足空间给 WiFi/MQTT 协议栈
ota_0,    app,  ota_0,   ,        0x400000,
ota_1,    app,  ota_1,   ,        0x400000,
# 约 8MB 的存储空间，用于存放资源文件或日志
storage,  data, spiffs,  ,        0x7F9000,
```

------

## 🧠 双核负载规划

针对高性能应用需求，本项目对 ESP32-S3 的两个核心进行了严格分工。

|   **任务类型**   | **绑定核心** | **优先级** |               **规划理由**               |
| :--------------: | :----------: | :--------: | :--------------------------------------: |
| **MQTT/OTA逻辑** |  **Core 0**  |     5      |       协议栈回调处理，不阻塞 UI。        |
| **UI 刷新/LCD**  |  **Core 1**  |     5      | 锁定 Core 1 专门处理绘图，确保显示流畅。 |
| **相机数据采集** |  **Core 0**  |     6      |      DVP 采样通过 DMA 写入 PSRAM。       |
|  **外设/WiFi**   |  **Core 0**  |    自动    |        协议栈默认运行在 Core 0。         |

## 🌿 功能分支说明
本项目通过不同的分支展示具体的外设应用，可以通过切换分支来查看对应的Demo：
| 分支名称 | 功能描述 | 核心外设 | 添加依赖命令 |
| :--: | :--: | :--: | :--: |
| `main` | **黄金骨架**——已配置16MB Flash + 8MB PSRAM自检 | - | - |
| [`feat-rgb-blink`](../../tree/feat-rgb-blink) | **板载RGB闪烁**——演示RMT/led_strip驱动 | GPIO48（RGB） | `idf.py add-dependency "espressif/led_strip^3.0.0"` |
| [`feat-st7789v-lcd`](../../tree/feat-st7789v-lcd) | **SPI LCD**2.0寸屏幕驱动演示 | FreeRTOS双核调度 + 8x16字符库 | - |
| [feat-lvgl](../../tree/feat-st7789v-lcd) | **LVGL**图形库屏幕演示 | FreeRTOS双核调度+LVGL图形库 | `idf.py add-dependency "lvgl/lvgl^9.2.2"`  `idf.py add-dependency "espressif/esp_lvgl_port^2.3.1"` |
| [feat-ov2640-cam](../../tree/feat-ov2640-cam) | **OV2640**摄像头采集 | OV2640 + DMA | `idf.py add-dependency "espressif/esp32-camera^2.0"` |
| [feat-wifi-app](../../tree/feat-wifi-app) | **WiFi/MQTT/OTA**——物联网基础演示 | WIFI-APP + ST7789 | `idf.py add-dependency "espressif/mqtt^1.0.0"` |

## 🛠️ 硬件避坑与引脚规划 (N16R8 专用)

**警告：** 由于使用了 **Octal PSRAM**，GPIO 33-37 已被内部电路占用，请务必避开。

### 1. 屏幕引脚 (ST7789 SPI)

| **功能** | **引脚** | **说明**      |
| -------- | -------- | ------------- |
| SCL/SDA  | 7 / 6    | SPI 通信      |
| CS/DC    | 5 / 4    | 片选/数据控制 |
| RES/BL   | 48 / 47  | 复位/背光     |

在开发 `feat-st7789v-lcd` 分支时，请注意以下实战总结：

- **引脚规划**：为避开 OV2640 摄像头和 I2S 语音模块，LCD 强制占用：`SCL:7, SDA:6, CS:5, DC:4, RES:48, BL:47`。
- **显示偏移补丁**：部分 ST7789 屏幕存在物理像素偏移。实战经验：在显示字符串时，建议在 `str` 前后各添加一个空格（例如 `" Hello "`），可有效解决首字母丢失（边缘遮挡）和末尾残影（橡皮擦效应）问题。
- **内存管理**：字符刷新建议使用 `MALLOC_CAP_DMA` 申请静态缓冲区，防止高频刷新下的内存碎片导致花屏。
### 2. 摄像头引脚 (OV2640 DVP)

|     **信号组**     |          **引脚映射**          |      备注      |
| :----------------: | :----------------------------: | :------------: |
|    **I²C控制**     |         SDA：1，SCL：2         |    SCCB协议    |
|     **同步线**     |    VSYNC:3, HREF:46, PCLK:8    |    关键时序    |
| **数据线 (D0-D7)** | 11, 12, 13, 14, 15, 16, 17, 18 |    并行数据    |
|      **其他**      |  XCLK: NC, RST: NC, PWDN: NC   | 软件控制或悬空 |

## 📡 WiFi 与 OTA 功能指南 (WIFI-APP)

本功能模块 (`components/WIFI-APP`) 实现了设备联网、消息订阅及远程升级功能。

### 1. 功能特性

- **WiFi 自动重连**：基于事件组 (`s_wifi_event_group`) 管理连接状态。
- **MQTT 通信**：
  - 集成 `esp_mqtt_client`。
  - 支持订阅特定 Topic 并将接收到的消息通过队列发送至 UI 任务显示。
- **OTA 升级**：
  - 支持 HTTPS OTA 升级。
  - 通过 MQTT 接收特定指令或 URL 触发固件更新。

### 2. 使用方法

1. **配置 WiFi**： 在 `menuconfig` 中配置 SSID 和 Password，或在 `wifi_app.h` 中修改默认宏定义。
2. **配置 MQTT Broker**： 在 `wifi_app.c` 中修改 `mqtt_cfg.broker.address.uri` 为自定义 MQTT 服务器地址。
3. **OTA 触发**： 发送包含升级 URL 的 MQTT 消息，设备解析后将自动进入 OTA 流程。

### 3. 核心代码逻辑

- **Core 1 (Main)**: 初始化 NVS、LCD 和 WiFi App，然后创建 `mqtt_msg_handler` 任务等待队列消息并刷新屏幕。
- **Core 0 (WiFi/MQTT)**: 处理底层的 TCP/IP 事件，接收到 MQTT 数据后，通过 `xQueueSend` 将数据转发给 Core 1。

## 🚀 快速开始

1. **克隆仓库并切换分支：**

   ```bash
   git clone -b feat-lvgl https://github.com/MRivarez/my-esp32s3-template.git
   ```

2. ❗❗**初始化配置：**

   ```bash
   idf.py menuconfig
   # Partition Table -> Custom partition table CSV -> 选 partitions.csv
   # Component config -> LVGL configuration -> Font Usage Enable built-in fonts -> 确认勾选项目中所需的字体
   # Example Connection Configuration -> 配置 WiFi 账号密码
   # Component config -> ESP HTTPS OTA -> Allow HTTP for OTA (WARNING: ONLY FOR TESTING PURPOSE, READ HELP)
   ```

3. **清理并编译：**

   ```bash
   idf.py fullclean
   idf.py build
   ```

4. **烧录：**

   ```bash
   idf.py flash monitor
   ```



