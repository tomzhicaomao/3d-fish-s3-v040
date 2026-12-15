# 3d-fish v0.40 PC 仿真与无头回归测试 (`sim/`)

无需烧录 ESP32-S3 开发板，直接在 PC 端编译运行端侧 C++ 渲染与生态核心代码（通过 `-DAQUARIUM_HOST_SIM` 垫片）。

## 1. 无头自动化回归测试（零外部依赖，仅需 `g++`）

```bash
cd sim
make test
```

自动验证 4 项量化验收门禁：
1. **P1 纯黑门控直方图与 Boids 开销**：8 条最重解剖生物 + 18 Boids，`pure_holo` + `glow=1.05`，断言 `blackFloor=10` 时 `0x0020 == 0`、`1..8` 极暗溢光 `< 2.0%`。
2. **P2 7 天生态压测（604,800 模拟秒）**：覆盖 Observer、Keeper+清洁工+日常投喂、Keeper 7 天断食不致死虚弱与投喂恢复、18 Boids × 10,000 帧掠食者惊散。
3. **P2 双槽原子 CRC32 掉电恢复**：10 次撕裂写/位翻转/截断/清零故障注入，`10/10` 无损回退。
4. **P1/P2 外设与双核队列**：32-bit 字节序交换、5 分钟开机窗口 + GPIO0 40–1200 ms 短按 10 分钟唤醒、WS2812 息屏熄灭、无锁 SPSC 队列 10,000 次压测、P99 帧抖动统计。

## 2. SDL2 桌面实时预览窗口

需先安装 SDL2 开发包（macOS: `brew install sdl2`；Ubuntu/Debian: `sudo apt install libsdl2-dev`）：

```bash
cd sim
make sdl
```

快捷键：
- `0` / `1` / `2`：切换纯黑门控 `blackFloor = 0 / 10 / 14`
- `M`：切换 Observer / Keeper 模式
- `F` / `S`：投喂浮料 / 沉料
- `B`：切换 Boids 数量（`0 / 12 / 18 / 20`）
- `Space`：触发喷泉气泡
- `D`：循环切换造景主题
- `Esc`：退出
