// Waveshare ESP32-S3-Zero N8R8 + ST7789, entry point for the shared aquarium.
// ESP32S3 Dev Module / 240MHz / Flash 8MB QIO / OPI PSRAM / USB CDC enabled.
#include <Arduino.h>
#include "S3BuildConfig.h"
// Enable 8MB Dual-OTA layout: trims JellyfishChase (4.27MB) & static Botanical/Planet bitmaps
// so firmware fits comfortably inside 3.68MB ota_0/ota_1 slots with 512KB LittleFS.
#define AQUARIUM_S3_DUAL_OTA 1
// One implementation keeps scene geometry, APIs and settings consistent across
// boards. BoardProfile.h selects pin mappings, model identity and first boot scene.
#include "../CyberAquariumC3/CyberAquariumC3.ino"
