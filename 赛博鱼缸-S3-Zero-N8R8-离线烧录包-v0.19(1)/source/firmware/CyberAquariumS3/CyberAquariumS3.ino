// Waveshare ESP32-S3-Zero N8R8 + 240x240 ST7789, v0.40-v0.50 S3 P1/P2 mainline entry point.
// ESP32S3 Dev Module / 240MHz / Flash 8MB QIO / OPI PSRAM / USB CDC enabled.
// ESP32-C3 is frozen on the v0.30 branch.
#include <Arduino.h>
#include "S3BuildConfig.h"
// Enable 8MB Dual-OTA layout: keeps firmware comfortably inside 3.68MB ota_0/ota_1 slots with 512KB LittleFS.
#define AQUARIUM_S3_DUAL_OTA 1
#include "../CyberAquariumC3/CyberAquariumC3.ino"
