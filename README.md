# 3d-fish v0.40–v0.50 · ESP32-S3 赛博全息鱼缸（P1/P2 重构版）

面向 **Waveshare ESP32-S3-Zero N8R8 / N16R8 + 240×240 ST7789 SPI LCD + 分光棱镜** 的双核解耦高帧率全息水族箱固件、Web Studio 2.0 控制台与 PC 桌面仿真套件。

> **分支说明**：ESP32-C3 冻结于 v0.30 分支；本主线自 v0.40 起专注释放 ESP32-S3 双核与 GDMA 硬件能力。

## 核心特性（v0.40–v0.50）

- **P1 丝滑全息渲染**：片内 SRAM 240×240 整帧（115.2 KB）+ `2×240×24` 片内 DMA 双条带异步推送（23.04 KB）+ `esp_lcd` 原生 SPI DMA + ST7789 硬件 `MADCTL` 镜像；解锁 50 ms 帧锁，支持 40 / 60 / 80 MHz SPI（默认 60 MHz）与 5 / 20 / 40 kHz 相机防频闪 PWM（默认 20 kHz）。
- **P1 纯黑门控与 Bloom 提速**：纯 C++ Stage 1+3 优化 `applyBloom60`（1.75× 提速），默认 `blackFloor = 10` 100% 消除暗室棱镜 `0x0020` 暗绿噪点，同时保留柔和外晕（支持 `0 / 10 / 14` 切换）。
- **P2 活着的生态与群游**：8 条全解剖主角鱼 + 0–20 条（默认 18 条）轻量霓虹 Boids 群游鱼群（遇掠食者自然惊散合拢）；支持 **Observer（观赏）** 与 **Keeper（饲养员，永不死亡，断食仅虚弱贴底、投喂恢复）** 双模式及底栖清洁工控藻闭环。
- **P2 双核隔离、板载氛围灯与控温唤醒**：Core 1 专注实时渲染，Core 0 隔离 WebServer、异步非阻塞 Wi-Fi 扫描、Open-Meteo 天气、GPIO21 WS2812 呼吸灯与 A/B 双槽 CRC32 原子持久化；支持 NTP/天气同步后自动关 Wi-Fi 控温，短按板载 GPIO0（40 ms–1.2 s）唤醒 10 分钟 Studio 窗口。
- **PC 桌面仿真与无头回归**：`sim/` 目录可直接编译运行端侧 C++ 渲染与生态核心，几秒内完成 7 天生态压测与纯黑直方图校验。

---

## 硬件接线（Waveshare ESP32-S3-Zero N8R8）

| GPIO | 功能 | 说明 |
| :--- | :--- | :--- |
| GPIO4 / 5 / 6 / 7 / 10 | ST7789 SPI2（SCK / RES / MOSI / CS / DC） | 240×240 IPS LCD |
| GPIO1 | 背光 LEDC PWM | 5 / 20 / 40 kHz，8-bit 256 级线性调光 |
| GPIO21 | 板载 WS2812 RGB 氛围灯 | 零外接物料，随昼夜/天气/投喂呼吸 |
| GPIO0 | Wi-Fi 控温短按唤醒键（板载 BOOT） | 40 ms–1.2 s 短按唤醒 10 分钟联调窗口 |
| GPIO19 / 20 | 原生 USB CDC / JTAG | 串口遥测与烧录 |
| GPIO33–37 | OPI PSRAM 内部独占 | 严禁占用 |

---

## 快速开始：下载即编译

### 方式 1：Arduino IDE 2.x（推荐新手）

1. 在 **首选项 → 附加开发板管理器网址** 中添加：
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. 在 **开发板管理器** 安装 **esp32 by Espressif Systems（3.x）**。
3. 在 **库管理器** 安装 **Adafruit GFX Library**（旧版兼容场景依赖；ST7789 已改用 ESP-IDF 原生 `esp_lcd`，无需安装 `Adafruit_ST7789`）。
4. 打开工程文件：
   `赛博鱼缸-S3-Zero-N8R8-离线烧录包-v0.19(1)/source/firmware/CyberAquariumS3/CyberAquariumS3.ino`
5. 在 **工具（Tools）** 菜单核对以下配置后点击 **编译 / 上传**：
   - Board: `ESP32S3 Dev Module`
   - CPU Frequency: `240MHz (WiFi)`
   - Flash Size: `8MB (64Mb)`（N16R8 选 `16MB`）
   - Flash Mode: `QIO 80MHz`
   - Partition Scheme: `Custom`（自动加载目录内 `partitions.csv` 双 OTA 分区）
   - PSRAM: `OPI PSRAM`
   - USB Mode: `Hardware CDC and JTAG`
   - USB CDC On Boot: `Enabled`

### 方式 2：命令行一键编译（`arduino-cli`）

- **macOS / Linux**：
  ```bash
  chmod +x "赛博鱼缸-S3-Zero-N8R8-离线烧录包-v0.19(1)/source/tools/build-firmware-s3.sh"
  "赛博鱼缸-S3-Zero-N8R8-离线烧录包-v0.19(1)/source/tools/build-firmware-s3.sh"
  ```
- **Windows (PowerShell)**：
  ```powershell
  .\赛博鱼缸-S3-Zero-N8R8-离线烧录包-v0.19(1)\source\tools\build-firmware-s3.ps1
  ```

### 方式 3：PC 无头回归测试与 SDL2 桌面仿真

无需硬件，仅需 `g++`（C++17）：

```bash
cd sim
make test   # 运行全部 4 项量化回归门禁（纯黑直方图、7天生态、10x双槽断电恢复、外设/队列）
make sdl    # 需要 SDL2 开发库，打开 240x240 实时桌面预览窗口
```

### Web Studio 2.0 控制台

```bash
cd studio && python3 -m http.server 8765 --bind 0.0.0.0
```
浏览器打开 `http://localhost:8765`，在右侧 **ESP32 联调** 面板填入设备 IP 或 `cyberfish.local`，即可控制生态模式、Boids 数量、相机 PWM / 纯黑门控 / 锁帧、Wi-Fi 控温模式并查看实时双核遥测。

---

## v0.40 新增 / 升级 HTTP API

- `GET /api/status`：返回 10 段微秒剖析 `stage_us`、`p99_ms`、`jitter_p99_ms`、`dma_largest_free`、`core0_pct`、`core1_pct`、`chip_temp_c`、`eco_mode`、`boid_count`、`algae`、`black_floor`、`pwm_khz`、`spi_mhz`、`lock_fps`、`wifi_thermal_sleep`
- `GET /api/wifi/scan`：非阻塞异步扫描，返回 `{"status":"scanning"|"done","networks":[...]}`
- `POST /api/eco/mode`：`mode=observer|keeper`
- `POST /api/eco/boids`：`count=0..20`
- `POST /api/camera`：`pwm_khz=5|20|40`、`black_floor=0|10|14`、`lock_fps=0|30|60`、`spi_mhz=40|60|80`
- `POST /api/wifi/thermal`：`enabled=0|1`
