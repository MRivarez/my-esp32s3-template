# ESP32-S3-N16R8 高性能开发模板

本仓库是为 **ESP32-S3-N16R8** (16MB Flash / 8MB Octal PSRAM) 定制的极简 ESP-IDF 开发模板，已预设好内存映射、分区表及双核任务架构。

## 🌟 硬件配置
- **硬件预设**：通过 `sdkconfig.defaults` 自动配置 16MB Flash（DIO模式） 和 8MB PSRAM（Octal模式）。
- **内存优化**：开启了 64KB Data Cache，优化了大容量内存访问速度。
- **分区表**：预设 16MB 全容量分区，完整包含10MB Factory程序空间和5MB Storage存储空间，支持大型固件和文件系统存储。
- **引脚安全**：已通过文档验证，避开了所有内部叠封引脚。


## 📂目录结构
- `main/`：存放业务逻辑代码。
- `components/`：存放独立驱动模块。
- `sdkconfig.defaults`：存放N16R8专用的高性能配置参数

## 🛠️ 使用方法
1. **克隆仓库**
   ```bash
   https://github.com/MRivarez/my-esp32s3-template.git
2. **清理并编译**
   ```bash
   idf.py fullclean
   idf.py build
3. **烧录**
   ```bash
   idf.py flash monitor
## 🌿 功能分支说明
本项目通过不同的分支展示具体的外设应用，可以通过切换分支来查看对应的Demo：
| 分支名称 | 功能描述 | 核心外设 |
| :--- | :--- | :--- |
| `main` | **黄金骨架**——已配置16MB Flash + 8MB PSRAM自检 | - |
| [`feat-rgb-blink`](../../tree/feat-rgb-blink) | **板载RGB闪烁**——演示RMT/led_strip驱动 | GPIO48（RGB） |
| [`feat-st7789v-lcd`](../../tree/feat-st7789v-lcd) | **SPI LCD**2.0寸屏幕驱动演示 | FreeRTOS双核调度 + 8x16字符库 |

### 如何克隆特定分支？
如果你只想克隆 RGB 项目，可以使用：
```bash
git clone -b feat-rgb-blink https://github.com/MRivarez/my-esp32s3-template.git 
```

## 🛠️ 硬件避坑指南 
### ST7789V LCD

在开发 `feat-st7789v-lcd` 分支时，请注意以下实战总结：

- **引脚规划**：为避开 OV2640 摄像头和 I2S 语音模块，LCD 强制占用：`SCL:7, SDA:6, CS:5, DC:4, RES:48, BL:47`。
- **显示偏移补丁**：部分 ST7789 屏幕存在物理像素偏移。实战经验：在显示字符串时，建议在 `str` 前后各添加一个空格（例如 `" Hello "`），可有效解决首字母丢失（边缘遮挡）和末尾残影（橡皮擦效应）问题。
- **内存管理**：字符刷新建议使用 `MALLOC_CAP_DMA` 申请静态缓冲区，防止高频刷新下的内存碎片导致花屏。