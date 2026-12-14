// Waveshare ESP32-S3-Zero N8R8 + ST7789, entry point for the shared aquarium.
// ESP32S3 Dev Module / 240MHz / Flash 8MB QIO / OPI PSRAM / USB CDC enabled.
#include <Arduino.h>
#include "S3BuildConfig.h"
// One implementation keeps scene geometry, APIs and settings consistent across
// boards. BoardProfile.h selects pin mappings, model identity and first boot scene.
#include "../CyberAquariumC3/CyberAquariumC3.ino"
