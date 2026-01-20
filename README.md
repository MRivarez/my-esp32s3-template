# ESP32-S3-N16R8 高性能开发模板

这是一个为 **ESP32-S3-N16R8** (16MB Flash / 8MB PSRAM) 定制的极简 ESP-IDF 开发模板。

## 🌟 模板特性
- **硬件预设**：通过 `sdkconfig.defaults` 自动配置 16MB Flash 和 8MB Octal PSRAM。
- **内存优化**：开启了 64KB Data Cache，优化了大容量内存访问速度。
- **分区表**：预设 16MB 全容量分区，支持大型固件和文件系统存储。
- **引脚安全**：已通过文档验证，避开了所有内部叠封引脚。

## 🚀核心配置
- **Flash**：16MB（DIO模式）
- **PSRAM**：8MB（Octal模式）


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
| `feat-st7789-lcd` | (规划中) 2.0寸屏幕驱动演示。 | SPI LCD |

### 如何克隆特定分支？
如果你只想克隆 RGB 项目，可以使用：
```bash
git clone -b feat-rgb-blink https://github.com/MRivarez/my-esp32s3-template.git