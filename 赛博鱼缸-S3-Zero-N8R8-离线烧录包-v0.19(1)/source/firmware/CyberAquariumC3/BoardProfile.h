#pragma once
#include <cstdint>

// v0.40+ mainline targets Waveshare ESP32-S3-Zero (N8R8 / N16R8) only.
// ESP32-C3 is frozen on the v0.30 branch.
#if !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(AQUARIUM_HOST_SIM)
#error "v0.40+ mainline requires ESP32-S3 (N8R8 / N16R8) or AQUARIUM_HOST_SIM."
#endif

// Physical GPIO numbers (never header positions) for Waveshare ESP32-S3-Zero:
// - Display ST7789 SPI2: GPIO4 (SCK), GPIO5 (RES), GPIO6 (MOSI), GPIO7 (CS), GPIO10 (DC)
// - Display Backlight PWM: GPIO1 (LEDC 5 / 20 / 40 kHz, 8-bit)
// - P2 Onboard RGB Ambient LED (WS2812 via RMT): GPIO21
// - P2 Wi-Fi Thermal Sleep Short-Press Wake Button (BOOT, active-low): GPIO0
// - P2 Optional External Wake Button (disabled by default): GPIO11
// - Reserved / Do Not Reassign:
//     * GPIO19 / GPIO20: Native USB CDC / JTAG
//     * GPIO33 - GPIO37: Octal OPI PSRAM (internal, not broken out)
//     * GPIO8 / GPIO9:   Future shared I2C (SDA / SCL)
//     * GPIO2:           Future ADC1 (only free non-strapping ADC1 pin)

constexpr bool IS_S3 = true;

#if defined(AQUARIUM_S3_N16R8)
constexpr const char *BOARD_NAME = "ESP32-S3 N16R8 (Quad Flash)";
constexpr const char *FIRMWARE_VERSION = "0.40-s3-n16r8";
#else
constexpr const char *BOARD_NAME = "Waveshare ESP32-S3-Zero N8R8";
constexpr const char *FIRMWARE_VERSION = "0.40-s3-p1p2";
#endif

constexpr const char *AP_PREFIX = "CyberFishS3";
constexpr const char *DISPLAY_LABEL = "ST7789 / S3";
constexpr const char *WIRING_LABEL = "SCK4 MOSI6 CS7 DC10 RES5 BL1";
constexpr const char *BOOT_SCENE_ID = "eco_reef";

// Display SPI2 & Backlight pins
constexpr int PIN_SCK  = 4;
constexpr int PIN_RES  = 5;
constexpr int PIN_MOSI = 6;
constexpr int PIN_CS   = 7;
constexpr int PIN_DC   = 10;
constexpr int PIN_BL   = 1;

// P2 Peripherals pins
#ifdef PIN_RGB_LED
#undef PIN_RGB_LED
#endif
constexpr int PIN_RGB_LED = 21;  // Onboard WS2812 RGB ambient LED (RMT)
constexpr int PIN_WAKE_BTN = 0;  // Onboard BOOT button, active-low, 40ms-1.2s short press
#if defined(AQUARIUM_WAKE_BTN_ALT_ENABLE)
constexpr int PIN_WAKE_BTN_ALT = 11;  // Optional external wake button (active-low)
#else
constexpr int PIN_WAKE_BTN_ALT = -1;  // Disabled by default; GPIO11 reserved if enabled
#endif
constexpr int PIN_WAKE_BTN_ALT_GPIO = 11;

// P1 Display SPI clock defaults (allowed: 40 / 60 / 80 MHz)
constexpr uint8_t SPI_SPEED_MIN_MHZ     = 40;
constexpr uint8_t SPI_SPEED_DEFAULT_MHZ = 40;
constexpr uint8_t SPI_SPEED_MAX_MHZ     = 80;
constexpr uint32_t SPI_SPEED_HZ         = static_cast<uint32_t>(SPI_SPEED_DEFAULT_MHZ) * 1000000u;

constexpr bool isValidSpiMhz(uint8_t mhz) {
  return mhz == 40 || mhz == 60 || mhz == 80;
}

constexpr uint8_t sanitizeSpiMhz(uint8_t mhz) {
  return isValidSpiMhz(mhz) ? mhz : SPI_SPEED_DEFAULT_MHZ;
}

// P1 Backlight LEDC PWM defaults (allowed: 5 / 20 / 40 kHz, 8-bit 256-level linearity on 80 MHz APB)
constexpr uint8_t BL_PWM_DEFAULT_KHZ = 20;
constexpr uint8_t BL_PWM_RES_BITS    = 8;

constexpr bool isValidBacklightPwmKhz(uint8_t khz) {
  return khz == 5 || khz == 20 || khz == 40;
}

constexpr uint8_t sanitizeBacklightPwmKhz(uint8_t khz) {
  return isValidBacklightPwmKhz(khz) ? khz : BL_PWM_DEFAULT_KHZ;
}

// P1 Frame pacing: 0 = unlocked free-running default; camera mode optional soft lock 30 or 60 FPS
constexpr uint32_t FRAME_INTERVAL_MS = 0;
constexpr uint8_t LOCK_FPS_DEFAULT   = 0;

constexpr bool isValidLockFps(uint8_t fps) {
  return fps == 0 || fps == 30 || fps == 60;
}
