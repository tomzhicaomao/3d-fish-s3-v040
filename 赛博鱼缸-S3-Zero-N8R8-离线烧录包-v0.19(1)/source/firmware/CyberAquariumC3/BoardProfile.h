#pragma once
#include <cstdint>

// Physical GPIO numbers, not header positions. ESP32-S3-Zero N8R8 leaves
// GPIO19/20 for USB, GPIO21 for its RGB LED and GPIO33-37 for Octal PSRAM.
#if defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr bool IS_S3 = true;
#if defined(AQUARIUM_S3_N16R8)
constexpr const char *BOARD_NAME = "ESP32-S3 N16R8 (Quad Flash)";
constexpr const char *FIRMWARE_VERSION = "0.19-s3-n16r8";
#else
constexpr const char *BOARD_NAME = "Waveshare ESP32-S3-Zero N8R8";
constexpr const char *FIRMWARE_VERSION = "0.30-s3-studio2";
#endif
constexpr const char *AP_PREFIX = "CyberFishS3";
constexpr const char *DISPLAY_LABEL = "ST7789 / S3";
constexpr const char *WIRING_LABEL = "SCK4 MOSI6 CS7 DC10 RES5 BL1";
constexpr const char *BOOT_SCENE_ID = "eco_reef";
constexpr int PIN_RES = 5;
constexpr int PIN_BL = 1;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
constexpr bool IS_S3 = false;
constexpr const char *BOARD_NAME = "ESP32-C3 SuperMini";
#if defined(AQUARIUM_C3_SCENE_TEST)
constexpr const char *FIRMWARE_VERSION = "0.19.1-c3-scene-test";
constexpr int PIN_BL = 1;
constexpr const char *WIRING_LABEL = "SCK4 SDA6 CS7 DC10 RES3 BL1";
#else
constexpr const char *FIRMWARE_VERSION = "0.15.2-c3";
constexpr const char *WIRING_LABEL = "SCK4 MOSI6 CS7 DC10 RES3";
#endif
constexpr const char *AP_PREFIX = "CyberFish";
constexpr const char *DISPLAY_LABEL = "ST7789 / C3";
constexpr const char *BOOT_SCENE_ID = "symbol_reef";
constexpr int PIN_RES = 3;
#else
#error "Select ESP32C3 Dev Module or ESP32S3 Dev Module."
#endif
constexpr int PIN_SCK = 4;
constexpr int PIN_MOSI = 6;
constexpr int PIN_CS = 7;
constexpr int PIN_DC = 10;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr uint32_t SPI_SPEED_HZ = 40000000;
#else
constexpr uint32_t SPI_SPEED_HZ = 27000000;
#endif
constexpr uint32_t FRAME_INTERVAL_MS = 50; // Target 20 FPS; actual FPS measured.
