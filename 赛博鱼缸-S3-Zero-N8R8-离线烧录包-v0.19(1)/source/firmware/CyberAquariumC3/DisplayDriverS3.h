#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include "BoardProfile.h"

#if !defined(AQUARIUM_HOST_SIM)
#include <driver/ledc.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#endif

/**
 * Plan A1 Display Driver for Waveshare ESP32-S3-Zero + 240x240 ST7789 SPI LCD.
 *
 * - Keeps the full 240x240 RGB565 scene framebuffer in internal SRAM (owned by caller).
 * - Allocates 2x 240x24 internal DMA strip buffers (23,040 bytes total) for ping-pong GDMA push.
 * - Core 0 high-priority task (priority 5) byte-swaps strip N+1 (32-bit dual-pixel swap) while
 *   GDMA transmits strip N via esp_lcd_panel_draw_bitmap and signals completion from ISR.
 * - Hardware MADCTL rotation + horizontal mirror with 240x320 ST7789 GRAM gap compensation.
 * - Runtime reconfigurable SPI clock (40/60/80 MHz) and LEDC backlight PWM (5/20/40 kHz, 8-bit).
 * - Self-contained 5x7 software font & Wi-Fi/test card renderer (zero Adafruit_ST7789 dependency).
 */
namespace displayS3 {

constexpr int kWidth = 240;
constexpr int kHeight = 240;
constexpr int kStripLines = 24;
constexpr int kStripCount = kHeight / kStripLines;  // 10 strips
constexpr size_t kStripPixels = static_cast<size_t>(kWidth) * kStripLines;  // 5,760 pixels
constexpr size_t kStripBytes = kStripPixels * sizeof(uint16_t);             // 11,520 bytes
constexpr size_t kTotalDmaBytes = kStripBytes * 2;                          // 23,040 bytes (23.04 KB)

static_assert(kHeight % kStripLines == 0, "Display height must be divisible by kStripLines");
static_assert((kStripPixels & 1u) == 0, "Strip pixel count must be even for 32-bit dual-pixel swap");

// RGB565 color constants (native little-endian)
constexpr uint16_t kColorBlack   = 0x0000;
constexpr uint16_t kColorWhite   = 0xFFFF;
constexpr uint16_t kColorRed     = 0xF800;
constexpr uint16_t kColorGreen   = 0x07E0;
constexpr uint16_t kColorBlue    = 0x001F;
constexpr uint16_t kColorCyan    = 0x07FF;
constexpr uint16_t kColorYellow  = 0xFFE0;
constexpr uint16_t kColorOrange  = 0xFD20;
constexpr uint16_t kColorDimGray = 0x39E7;

struct MadctlConfig {
  bool swapXy;
  bool mirrorX;
  bool mirrorY;
  int xGap;
  int yGap;
};

/**
 * Computes ST7789 MADCTL flags and 240x320 GRAM window gap for a 240x240 panel.
 * Horizontal mirror flips the visible screen X axis for all 4 rotations.
 */
constexpr MadctlConfig computeMadctl(uint8_t rotation, bool mirror) {
  switch (rotation & 3u) {
    case 0:  // 0 deg: screen X = MX (240 axis), screen Y = MY (320 axis)
      return {false, mirror, false, 0, 0};
    case 1:  // 90 deg CW: MV=1, base MX=1, MY=0; screen X = MY (320 axis)
      return {true, true, mirror, mirror ? 80 : 0, 0};
    case 2:  // 180 deg: MV=0, base MX=1, MY=1; screen X = MX, MY=1 -> yGap=80
      return {false, !mirror, true, 0, 80};
    default: // 270 deg CW: MV=1, base MX=0, MY=1; screen X = MY, MY=1 -> xGap=80
      return {true, false, !mirror, (!mirror) ? 80 : 0, 0};
  }
}

/**
 * Fast 32-bit dual-pixel RGB565 big-endian byte swap (host-portable, strict-aliasing safe).
 * Transforms [L0 H0 L1 H1] -> [H0 L0 H1 L1] two pixels per iteration.
 */
inline void swapStripRGB565(uint16_t *dst, const uint16_t *src, size_t pixelCount) {
  const size_t pairs = pixelCount >> 1;
  const uint8_t *s = reinterpret_cast<const uint8_t *>(src);
  uint8_t *d = reinterpret_cast<uint8_t *>(dst);
  for (size_t i = 0; i < pairs; ++i) {
    uint32_t px = 0;
    std::memcpy(&px, s + (i << 2), sizeof(uint32_t));
    px = ((px & 0x00FF00FFu) << 8) | ((px & 0xFF00FF00u) >> 8);
    std::memcpy(d + (i << 2), &px, sizeof(uint32_t));
  }
  if (pixelCount & 1u) {
    const uint16_t p = src[pixelCount - 1];
    dst[pixelCount - 1] = static_cast<uint16_t>((p << 8) | (p >> 8));
  }
}

// Compact 5x7 ASCII bitmap font (column-major 5 bytes per glyph).
namespace font5x7 {

inline void getGlyph(char c, uint8_t out[5]) {
  static constexpr uint8_t kSpace[5] = {0x00, 0x00, 0x00, 0x00, 0x00};
  static constexpr uint8_t kDigits[10][5] = {
      {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
      {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
      {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
      {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
      {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
      {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
      {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
      {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
      {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
      {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
  };
  static constexpr uint8_t kUpper[26][5] = {
      {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
      {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
      {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
      {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
      {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
      {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
      {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
      {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
      {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
      {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
      {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
      {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
      {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
      {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
      {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
      {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
      {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
      {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
      {0x46, 0x49, 0x49, 0x49, 0x31}, // S
      {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
      {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
      {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
      {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
      {0x63, 0x14, 0x08, 0x14, 0x63}, // X
      {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
      {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
  };
  static constexpr uint8_t kLower[26][5] = {
      {0x20, 0x54, 0x54, 0x54, 0x78}, // a
      {0x7F, 0x48, 0x44, 0x44, 0x38}, // b
      {0x38, 0x44, 0x44, 0x44, 0x20}, // c
      {0x38, 0x44, 0x44, 0x48, 0x7F}, // d
      {0x38, 0x54, 0x54, 0x54, 0x18}, // e
      {0x08, 0x7E, 0x09, 0x01, 0x02}, // f
      {0x0C, 0x52, 0x52, 0x52, 0x3E}, // g
      {0x7F, 0x08, 0x04, 0x04, 0x78}, // h
      {0x00, 0x44, 0x7D, 0x40, 0x00}, // i
      {0x20, 0x40, 0x44, 0x3D, 0x00}, // j
      {0x7F, 0x10, 0x28, 0x44, 0x00}, // k
      {0x00, 0x41, 0x7F, 0x40, 0x00}, // l
      {0x7C, 0x04, 0x18, 0x04, 0x78}, // m
      {0x7C, 0x08, 0x04, 0x04, 0x78}, // n
      {0x38, 0x44, 0x44, 0x44, 0x38}, // o
      {0x7C, 0x14, 0x14, 0x14, 0x08}, // p
      {0x08, 0x14, 0x14, 0x18, 0x7C}, // q
      {0x7C, 0x08, 0x04, 0x04, 0x08}, // r
      {0x48, 0x54, 0x54, 0x54, 0x20}, // s
      {0x04, 0x3F, 0x44, 0x40, 0x20}, // t
      {0x3C, 0x40, 0x40, 0x20, 0x7C}, // u
      {0x1C, 0x20, 0x40, 0x20, 0x1C}, // v
      {0x3C, 0x40, 0x30, 0x40, 0x3C}, // w
      {0x44, 0x28, 0x10, 0x28, 0x44}, // x
      {0x0C, 0x50, 0x50, 0x50, 0x3C}, // y
      {0x44, 0x64, 0x54, 0x4C, 0x44}, // z
  };

  if (c >= '0' && c <= '9') {
    std::memcpy(out, kDigits[c - '0'], 5);
    return;
  }
  if (c >= 'A' && c <= 'Z') {
    std::memcpy(out, kUpper[c - 'A'], 5);
    return;
  }
  if (c >= 'a' && c <= 'z') {
    std::memcpy(out, kLower[c - 'a'], 5);
    return;
  }
  switch (c) {
    case '.': { const uint8_t g[5] = {0x00, 0x60, 0x60, 0x00, 0x00}; std::memcpy(out, g, 5); return; }
    case ',': { const uint8_t g[5] = {0x00, 0x50, 0x30, 0x00, 0x00}; std::memcpy(out, g, 5); return; }
    case ':': { const uint8_t g[5] = {0x00, 0x36, 0x36, 0x00, 0x00}; std::memcpy(out, g, 5); return; }
    case '-': { const uint8_t g[5] = {0x08, 0x08, 0x08, 0x08, 0x08}; std::memcpy(out, g, 5); return; }
    case '_': { const uint8_t g[5] = {0x40, 0x40, 0x40, 0x40, 0x40}; std::memcpy(out, g, 5); return; }
    case '/': { const uint8_t g[5] = {0x20, 0x10, 0x08, 0x04, 0x02}; std::memcpy(out, g, 5); return; }
    case '=': { const uint8_t g[5] = {0x14, 0x14, 0x14, 0x14, 0x14}; std::memcpy(out, g, 5); return; }
    case '!': { const uint8_t g[5] = {0x00, 0x00, 0x5F, 0x00, 0x00}; std::memcpy(out, g, 5); return; }
    case '?': { const uint8_t g[5] = {0x02, 0x01, 0x51, 0x09, 0x06}; std::memcpy(out, g, 5); return; }
    case '+': { const uint8_t g[5] = {0x08, 0x08, 0x3E, 0x08, 0x08}; std::memcpy(out, g, 5); return; }
    case '(': { const uint8_t g[5] = {0x00, 0x1C, 0x22, 0x41, 0x00}; std::memcpy(out, g, 5); return; }
    case ')': { const uint8_t g[5] = {0x00, 0x41, 0x22, 0x1C, 0x00}; std::memcpy(out, g, 5); return; }
    case '@': { const uint8_t g[5] = {0x32, 0x49, 0x79, 0x41, 0x3E}; std::memcpy(out, g, 5); return; }
    case '#': { const uint8_t g[5] = {0x14, 0x7F, 0x14, 0x7F, 0x14}; std::memcpy(out, g, 5); return; }
    case '%': { const uint8_t g[5] = {0x23, 0x13, 0x08, 0x64, 0x62}; std::memcpy(out, g, 5); return; }
    default:  std::memcpy(out, kSpace, 5); return;
  }
}

}  // namespace font5x7

// Lightweight 240x240 RGB565 software drawing helpers for cards/overlays (no Adafruit_GFX required).
namespace canvas {

inline void fillScreen(uint16_t *fb, uint16_t color) {
  if (!fb) return;
  if (color == 0) {
    std::memset(fb, 0, static_cast<size_t>(kWidth) * kHeight * sizeof(uint16_t));
    return;
  }
  const size_t total = static_cast<size_t>(kWidth) * kHeight;
  for (size_t i = 0; i < total; ++i) fb[i] = color;
}

inline void fillRect(uint16_t *fb, int x, int y, int w, int h, uint16_t color) {
  if (!fb || w <= 0 || h <= 0) return;
  const int x0 = x < 0 ? 0 : x;
  const int y0 = y < 0 ? 0 : y;
  const int x1 = (x + w > kWidth) ? kWidth : (x + w);
  const int y1 = (y + h > kHeight) ? kHeight : (y + h);
  for (int row = y0; row < y1; ++row) {
    uint16_t *dst = fb + row * kWidth;
    for (int col = x0; col < x1; ++col) dst[col] = color;
  }
}

inline void drawRect(uint16_t *fb, int x, int y, int w, int h, uint16_t color) {
  if (!fb || w <= 0 || h <= 0) return;
  fillRect(fb, x, y, w, 1, color);
  fillRect(fb, x, y + h - 1, w, 1, color);
  fillRect(fb, x, y, 1, h, color);
  fillRect(fb, x + w - 1, y, 1, h, color);
}

inline void drawChar(uint16_t *fb, int x, int y, char c, uint16_t color, uint8_t scale = 1) {
  if (!fb || scale == 0) return;
  uint8_t glyph[5];
  font5x7::getGlyph(c, glyph);
  for (int col = 0; col < 5; ++col) {
    const uint8_t bits = glyph[col];
    for (int row = 0; row < 7; ++row) {
      if (bits & (1u << row)) {
        fillRect(fb, x + col * scale, y + row * scale, scale, scale, color);
      }
    }
  }
}

inline void drawText(uint16_t *fb, int x, int y, const char *text, uint16_t color, uint8_t scale = 1) {
  if (!fb || !text || scale == 0) return;
  int cx = x;
  const int step = 6 * scale;
  for (const char *p = text; *p; ++p) {
    if (cx + 5 * scale > kWidth) break;
    drawChar(fb, cx, y, *p, color, scale);
    cx += step;
  }
}

inline void renderWifiInfoCard(uint16_t *fb, bool staConnected, const char *ssidOrAp,
                               const char *localOrPass, const char *ipText) {
  fillScreen(fb, kColorBlack);
  drawRect(fb, 0, 0, kWidth, kHeight, kColorDimGray);
  if (staConnected) {
    drawText(fb, 16, 26, "Home Wi-Fi", kColorCyan, 1);
    drawText(fb, 16, 86, "Local URL", kColorCyan, 1);
    drawText(fb, 16, 146, "IP Address", kColorCyan, 1);
    drawText(fb, 16, 44, ssidOrAp ? ssidOrAp : "--", kColorWhite, 2);
    drawText(fb, 16, 104, localOrPass ? localOrPass : "cyberfish.local", kColorWhite, 2);
    drawText(fb, 16, 164, ipText ? ipText : "--", kColorWhite, 2);
  } else {
    drawText(fb, 16, 30, "Wi-Fi Hotspot", kColorCyan, 1);
    drawText(fb, 16, 96, "Password", kColorCyan, 1);
    drawText(fb, 16, 162, "IP", kColorCyan, 1);
    drawText(fb, 16, 48, ssidOrAp ? ssidOrAp : "Unavailable", kColorWhite, 2);
    drawText(fb, 16, 114, localOrPass ? localOrPass : "--", kColorWhite, 2);
    drawText(fb, 16, 180, ipText ? ipText : "--", kColorWhite, 2);
  }
}

inline void renderTestCard(uint16_t *fb, uint8_t spiMhz, uint8_t pwmKhz) {
  fillScreen(fb, kColorBlack);
  fillRect(fb, 0, 0, 80, 75, kColorRed);
  fillRect(fb, 80, 0, 80, 75, kColorGreen);
  fillRect(fb, 160, 0, 80, 75, kColorBlue);
  drawRect(fb, 0, 0, kWidth, kHeight, kColorWhite);
  drawRect(fb, 2, 2, kWidth - 4, kHeight - 4, kColorCyan);
  drawText(fb, 20, 92, DISPLAY_LABEL, kColorWhite, 2);
  drawText(fb, 20, 124, "Top: RED  GREEN  BLUE", kColorWhite, 1);
  drawText(fb, 20, 144, WIRING_LABEL, kColorWhite, 1);
  char line[48];
  std::snprintf(line, sizeof(line), "SPI %uMHz / PWM %ukHz",
                static_cast<unsigned>(spiMhz), static_cast<unsigned>(pwmKhz));
  drawText(fb, 20, 166, line, kColorCyan, 1);
  drawText(fb, 20, 188, "240x240 DMA Ping-Pong", kColorYellow, 1);
  drawText(fb, 20, 208, "Serial t:test / r:rot", kColorWhite, 1);
}

}  // namespace canvas

class DisplayDriverS3 {
 public:
  class ScopedUnmirror {
   public:
    explicit ScopedUnmirror(DisplayDriverS3 &drv) : drv_(drv) {
      drv_.setTemporaryUnmirror(true);
    }
    ~ScopedUnmirror() {
      drv_.setTemporaryUnmirror(false);
    }
    ScopedUnmirror(const ScopedUnmirror &) = delete;
    ScopedUnmirror &operator=(const ScopedUnmirror &) = delete;

   private:
    DisplayDriverS3 &drv_;
  };

  bool begin(uint8_t spiMhz = SPI_SPEED_DEFAULT_MHZ,
             uint8_t pwmKhz = BL_PWM_DEFAULT_KHZ,
             uint8_t rotation = 0,
             bool mirror = false,
             bool invert = true) {
    rotation_ = rotation & 3u;
    mirror_ = mirror;
    invert_ = invert;
    temporaryUnmirror_ = false;
    spiMhz_ = sanitizeSpiMhz(spiMhz);
    pwmKhz_ = sanitizeBacklightPwmKhz(pwmKhz);

#if defined(AQUARIUM_HOST_SIM)
    initialized_ = true;
    return true;
#else
    if (initialized_) return true;

    // 1. Allocate 2x 240x24 internal DMA strip buffers (23,040 bytes total)
    for (int i = 0; i < 2; ++i) {
      stripBuf_[i] = static_cast<uint16_t *>(
          heap_caps_malloc(kStripBytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
      if (!stripBuf_[i]) {
        cleanupBuffers();
        return false;
      }
      std::memset(stripBuf_[i], 0, kStripBytes);
    }

    // 2. Configure backlight LEDC PWM (8-bit, 5/20/40 kHz) starting dark
    initBacklightPwm(pwmKhz_);
    setBrightness(0);

    // 3. Initialize SPI2 host bus
    spi_bus_config_t busCfg = {};
    busCfg.mosi_io_num = PIN_MOSI;
    busCfg.miso_io_num = -1;
    busCfg.sclk_io_num = PIN_SCK;
    busCfg.quadwp_io_num = -1;
    busCfg.quadhd_io_num = -1;
    busCfg.max_transfer_sz = static_cast<int>(kStripBytes);
    const esp_err_t busErr = spi_bus_initialize(SPI2_HOST, &busCfg, SPI_DMA_CH_AUTO);
    if (busErr != ESP_OK && busErr != ESP_ERR_INVALID_STATE) {
      cleanupBuffers();
      return false;
    }
    busInitialized_ = true;

    // 4. Create FreeRTOS sync primitives
    semStripDone_ = xSemaphoreCreateBinary();
    semFrameIdle_ = xSemaphoreCreateBinary();
    if (!semStripDone_ || !semFrameIdle_) {
      cleanupBuffers();
      return false;
    }
    xSemaphoreGive(semFrameIdle_);

    // 5. Create esp_lcd panel IO + ST7789 panel (fallback to 40 MHz if high clock fails)
    if (!initPanelWithClock(spiMhz_, true)) {
      if (spiMhz_ != SPI_SPEED_MIN_MHZ && initPanelWithClock(SPI_SPEED_MIN_MHZ, true)) {
        spiMhz_ = SPI_SPEED_MIN_MHZ;
      } else {
        cleanupBuffers();
        return false;
      }
    }

    // 6. Launch dedicated Core 0 high-priority DMA push task (priority 5)
    const BaseType_t created = xTaskCreatePinnedToCore(
        pushTaskEntry, "disp_dma", 3072, this, 5, &pushTaskHandle_, 0);
    if (created != pdPASS) {
      cleanupBuffers();
      return false;
    }

    initialized_ = true;
    return true;
#endif
  }

  /**
   * Submits a 240x240 RGB565 internal SRAM framebuffer for asynchronous Core 0 DMA push.
   * Atomically acquires the idle semaphore before waking Core 0 so immediate waitIdle() is race-free.
   */
  void submitFrame(const uint16_t *frame240x240) {
    if (!initialized_ || !frame240x240) return;
#if defined(AQUARIUM_HOST_SIM)
    lastSubmittedFrame_ = frame240x240;
    ++framesSubmitted_;
#else
    xSemaphoreTake(semFrameIdle_, portMAX_DELAY);
    busy_ = true;
    pendingFrame_ = frame240x240;
    xTaskNotifyGive(pushTaskHandle_);
#endif
  }

  /** Submits a frame and blocks until all 10 DMA strips have completed transmission. */
  void pushFrameSync(const uint16_t *frame240x240) {
    submitFrame(frame240x240);
    waitIdle();
  }

  /** Blocks until Core 0 finishes pushing the current frame (safe before touching panel or fb). */
  void waitIdle() {
    if (!initialized_) return;
#if !defined(AQUARIUM_HOST_SIM)
    if (semFrameIdle_) {
      xSemaphoreTake(semFrameIdle_, portMAX_DELAY);
      xSemaphoreGive(semFrameIdle_);
    }
#endif
  }

  bool isBusy() const {
#if defined(AQUARIUM_HOST_SIM)
    return false;
#else
    return busy_;
#endif
  }

  /** Hardware MADCTL rotation (0..3) and horizontal mirror (zero CPU pixel swaps). */
  void setRotationAndMirror(uint8_t rotation, bool mirror) {
    rotation_ = rotation & 3u;
    mirror_ = mirror;
    applyMadctl();
  }

  /** Temporarily disables hardware mirror (e.g. for Wi-Fi credentials or test card). */
  void setTemporaryUnmirror(bool unmirror) {
    if (temporaryUnmirror_ == unmirror) return;
    temporaryUnmirror_ = unmirror;
    applyMadctl();
  }

  void setInvert(bool invert) {
    invert_ = invert;
#if !defined(AQUARIUM_HOST_SIM)
    if (initialized_ && panelHandle_) {
      waitIdle();
      esp_lcd_panel_invert_color(panelHandle_, invert_);
    }
#endif
  }

  void setDisplayEnabled(bool enabled) {
    displayEnabled_ = enabled;
#if !defined(AQUARIUM_HOST_SIM)
    if (initialized_ && panelHandle_) {
      waitIdle();
      esp_lcd_panel_disp_on_off(panelHandle_, enabled);
    }
#endif
  }

  /**
   * Runtime SPI clock reconfiguration (40 / 60 / 80 MHz).
   * Waits for DMA idle, recreates panel IO/device at target clock, and falls back to 40 MHz on error.
   */
  bool setSpiMhz(uint8_t mhz) {
    if (!isValidSpiMhz(mhz)) return false;
    if (mhz == spiMhz_) return true;
#if defined(AQUARIUM_HOST_SIM)
    spiMhz_ = mhz;
    return true;
#else
    if (!initialized_) {
      spiMhz_ = mhz;
      return true;
    }
    waitIdle();
    const uint8_t prevMhz = spiMhz_;
    teardownPanel();
    if (initPanelWithClock(mhz, false)) {
      spiMhz_ = mhz;
      return true;
    }
    // Fallback cleanly to 40 MHz (or previous working clock)
    if (initPanelWithClock(SPI_SPEED_MIN_MHZ, false)) {
      spiMhz_ = SPI_SPEED_MIN_MHZ;
    } else {
      initPanelWithClock(prevMhz, false);
    }
    return false;
#endif
  }

  /**
   * Runtime backlight LEDC PWM frequency reconfiguration (5 / 20 / 40 kHz, 8-bit resolution).
   */
  bool setBacklightPwmKhz(uint8_t khz) {
    if (!isValidBacklightPwmKhz(khz)) return false;
    pwmKhz_ = khz;
#if !defined(AQUARIUM_HOST_SIM)
    initBacklightPwm(pwmKhz_);
    setBrightness(brightness_);
#endif
    return true;
  }

  /** Sets backlight duty directly in [0..255]. */
  void setBrightness(uint8_t level) {
    brightness_ = level;
#if !defined(AQUARIUM_HOST_SIM)
    ledc_set_duty(LEDC_LOW_SPEED_MODE, kBlChannel, brightness_);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, kBlChannel);
#endif
  }

  /** Convenience helper matching percentage-based backlight settings (0..100%). */
  void setBrightnessPct(uint8_t pct, bool sleeping = false) {
    if (sleeping) {
      setBrightness(0);
      return;
    }
    const uint8_t clamped = pct > 100 ? 100 : pct;
    setBrightness(static_cast<uint8_t>((static_cast<uint16_t>(clamped) * 255u) / 100u));
  }

  /** Renders Wi-Fi credentials card directly into scratch 240x240 buffer and pushes unmirrored. */
  void showWifiInfoCard(uint16_t *fb240x240, bool staConnected, const char *ssidOrAp,
                        const char *localOrPass, const char *ipText) {
    if (!fb240x240) return;
    waitIdle();
    ScopedUnmirror unmirror(*this);
    canvas::renderWifiInfoCard(fb240x240, staConnected, ssidOrAp, localOrPass, ipText);
    pushFrameSync(fb240x240);
  }

  /** Renders hardware test card directly into scratch 240x240 buffer and pushes unmirrored. */
  void showTestCard(uint16_t *fb240x240) {
    if (!fb240x240) return;
    waitIdle();
    ScopedUnmirror unmirror(*this);
    canvas::renderTestCard(fb240x240, spiMhz_, pwmKhz_);
    pushFrameSync(fb240x240);
  }

  // Telemetry & state getters
  uint32_t getLastPushUs() const { return lastPushUs_; }
  uint8_t spiMhz() const { return spiMhz_; }
  uint8_t backlightPwmKhz() const { return pwmKhz_; }
  uint8_t brightness() const { return brightness_; }
  uint8_t rotation() const { return rotation_; }
  bool mirror() const { return mirror_; }
  bool effectiveMirror() const { return temporaryUnmirror_ ? false : mirror_; }
  bool isInitialized() const { return initialized_; }

#if defined(AQUARIUM_HOST_SIM)
  uint32_t framesSubmitted() const { return framesSubmitted_; }
  const uint16_t *lastSubmittedFrame() const { return lastSubmittedFrame_; }
#endif

 private:
#if !defined(AQUARIUM_HOST_SIM)
  static constexpr ledc_timer_t kBlTimer = LEDC_TIMER_0;
  static constexpr ledc_channel_t kBlChannel = LEDC_CHANNEL_0;

  static bool IRAM_ATTR onColorTransDone(esp_lcd_panel_io_handle_t,
                                         esp_lcd_panel_io_event_data_t *,
                                         void *userCtx) {
    auto *self = static_cast<DisplayDriverS3 *>(userCtx);
    BaseType_t highTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(self->semStripDone_, &highTaskWoken);
    return highTaskWoken == pdTRUE;
  }

  static void pushTaskEntry(void *arg) {
    static_cast<DisplayDriverS3 *>(arg)->pushTaskLoop();
  }

  void pushTaskLoop() {
    for (;;) {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      const uint16_t *fb = pendingFrame_;
      if (fb && panelHandle_) {
        const int64_t t0 = esp_timer_get_time();

        // Ping-pong 10 strips of 240x24 pixels:
        // Strip 0 is swapped first, then while GDMA sends strip S, Core 0 swaps strip S+1.
        int active = 0;
        swapStripRGB565(stripBuf_[active], fb, kStripPixels);

        for (int s = 0; s < kStripCount; ++s) {
          const int yStart = s * kStripLines;
          const int yEnd = yStart + kStripLines;
          esp_lcd_panel_draw_bitmap(panelHandle_, 0, yStart, kWidth, yEnd, stripBuf_[active]);

          const int next = active ^ 1;
          if (s + 1 < kStripCount) {
            const uint16_t *nextSrc = fb + static_cast<size_t>(s + 1) * kStripPixels;
            swapStripRGB565(stripBuf_[next], nextSrc, kStripPixels);
          }
          xSemaphoreTake(semStripDone_, portMAX_DELAY);
          active = next;
        }

        lastPushUs_ = static_cast<uint32_t>(esp_timer_get_time() - t0);
      }
      busy_ = false;
      xSemaphoreGive(semFrameIdle_);
    }
  }

  void initBacklightPwm(uint8_t khz) {
    ledc_timer_config_t timerCfg = {};
    timerCfg.speed_mode = LEDC_LOW_SPEED_MODE;
    timerCfg.duty_resolution = static_cast<ledc_timer_bit_t>(BL_PWM_RES_BITS);
    timerCfg.timer_num = kBlTimer;
    timerCfg.freq_hz = static_cast<uint32_t>(khz) * 1000u;
    timerCfg.clk_cfg = LEDC_AUTO_CLK;
    ledc_timer_config(&timerCfg);

    ledc_channel_config_t chCfg = {};
    chCfg.gpio_num = PIN_BL;
    chCfg.speed_mode = LEDC_LOW_SPEED_MODE;
    chCfg.channel = kBlChannel;
    chCfg.intr_type = LEDC_INTR_DISABLE;
    chCfg.timer_sel = kBlTimer;
    chCfg.duty = brightness_;
    chCfg.hpoint = 0;
    ledc_channel_config(&chCfg);
  }

  bool initPanelWithClock(uint8_t mhz, bool hardReset) {
    esp_lcd_panel_io_spi_config_t ioCfg = {};
    ioCfg.cs_gpio_num = PIN_CS;
    ioCfg.dc_gpio_num = PIN_DC;
    ioCfg.spi_mode = 0;
    ioCfg.pclk_hz = static_cast<unsigned int>(mhz) * 1000000u;
    ioCfg.trans_queue_depth = 2;
    ioCfg.on_color_trans_done = onColorTransDone;
    ioCfg.user_ctx = this;
    ioCfg.lcd_cmd_bits = 8;
    ioCfg.lcd_param_bits = 8;

    if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST,
                                 &ioCfg, &ioHandle_) != ESP_OK) {
      ioHandle_ = nullptr;
      return false;
    }

    esp_lcd_panel_dev_config_t panelCfg = {};
    panelCfg.reset_gpio_num = hardReset ? PIN_RES : -1;
    panelCfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    panelCfg.bits_per_pixel = 16;

    if (esp_lcd_new_panel_st7789(ioHandle_, &panelCfg, &panelHandle_) != ESP_OK) {
      esp_lcd_panel_io_del(ioHandle_);
      ioHandle_ = nullptr;
      panelHandle_ = nullptr;
      return false;
    }

    if (hardReset) {
      esp_lcd_panel_reset(panelHandle_);
      esp_lcd_panel_init(panelHandle_);
    }
    esp_lcd_panel_invert_color(panelHandle_, invert_);
    applyMadctlUnlocked();
    esp_lcd_panel_disp_on_off(panelHandle_, displayEnabled_);
    return true;
  }

  void teardownPanel() {
    if (panelHandle_) {
      esp_lcd_panel_del(panelHandle_);
      panelHandle_ = nullptr;
    }
    if (ioHandle_) {
      esp_lcd_panel_io_del(ioHandle_);
      ioHandle_ = nullptr;
    }
  }

  void applyMadctlUnlocked() {
    if (!panelHandle_) return;
    const MadctlConfig cfg = computeMadctl(rotation_, effectiveMirror());
    esp_lcd_panel_swap_xy(panelHandle_, cfg.swapXy);
    esp_lcd_panel_mirror(panelHandle_, cfg.mirrorX, cfg.mirrorY);
    esp_lcd_panel_set_gap(panelHandle_, cfg.xGap, cfg.yGap);
  }

  void cleanupBuffers() {
    teardownPanel();
    for (int i = 0; i < 2; ++i) {
      if (stripBuf_[i]) {
        heap_caps_free(stripBuf_[i]);
        stripBuf_[i] = nullptr;
      }
    }
    if (semStripDone_) { vSemaphoreDelete(semStripDone_); semStripDone_ = nullptr; }
    if (semFrameIdle_) { vSemaphoreDelete(semFrameIdle_); semFrameIdle_ = nullptr; }
  }
#endif

  void applyMadctl() {
#if !defined(AQUARIUM_HOST_SIM)
    if (!initialized_ || !panelHandle_) return;
    waitIdle();
    applyMadctlUnlocked();
#endif
  }

  bool initialized_ = false;
  bool busInitialized_ = false;
  bool invert_ = true;
  bool mirror_ = false;
  bool temporaryUnmirror_ = false;
  bool displayEnabled_ = true;
  uint8_t rotation_ = 0;
  uint8_t spiMhz_ = SPI_SPEED_DEFAULT_MHZ;
  uint8_t pwmKhz_ = BL_PWM_DEFAULT_KHZ;
  uint8_t brightness_ = 0;
  volatile uint32_t lastPushUs_ = 0;
  volatile bool busy_ = false;

#if defined(AQUARIUM_HOST_SIM)
  uint32_t framesSubmitted_ = 0;
  const uint16_t *lastSubmittedFrame_ = nullptr;
#else
  uint16_t *stripBuf_[2] = {nullptr, nullptr};
  const uint16_t *volatile pendingFrame_ = nullptr;
  esp_lcd_panel_io_handle_t ioHandle_ = nullptr;
  esp_lcd_panel_handle_t panelHandle_ = nullptr;
  SemaphoreHandle_t semStripDone_ = nullptr;
  SemaphoreHandle_t semFrameIdle_ = nullptr;
  TaskHandle_t pushTaskHandle_ = nullptr;
#endif
};

}  // namespace displayS3
