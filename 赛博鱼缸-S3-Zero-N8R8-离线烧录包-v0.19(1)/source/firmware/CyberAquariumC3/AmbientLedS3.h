#pragma once
#include <cmath>
#include <cstdint>
#include "BoardProfile.h"

#if !defined(AQUARIUM_HOST_SIM)
#if defined(ARDUINO)
#include <Arduino.h>
#include <esp32-hal-rgb-led.h>
#endif
#endif

/**
 * Core 0 Onboard WS2812 Ambient LED controller (GPIO21 on Waveshare ESP32-S3-Zero).
 *
 * - Uses Arduino-ESP32 native RMT-backed neopixelWrite() with zero external libraries.
 * - Smooth ~25 Hz breathing effect adapting to day/night phase (0..4) and weather (rain/snow).
 * - Brief 2.0 s highlight pulses for feeding and fountain events.
 * - Automatically turns completely OFF (0, 0, 0) when displaySleeping == true.
 * - 100% host-compilable under AQUARIUM_HOST_SIM for unit testing.
 */
namespace ambientLed {

struct RgbColor {
  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
};

struct AmbientState {
  float dayPhase = 1.5f;         // [0..4): 0..1 dawn, 1..2 day, 2..3 dusk, 3..4 night
  bool isRaining = false;
  bool isSnowing = false;
  bool displaySleeping = false;
  bool enabled = true;
};

class AmbientLedS3 {
 public:
  static constexpr uint32_t kUpdateIntervalMs = 40;    // 25 Hz update rate
  static constexpr uint32_t kPulseDurationMs  = 2000;  // 2.0 s event highlight pulse
  static constexpr uint8_t  kDefaultMaxBright = 52;    // Subtle desk glow (0..255)

  void begin(uint8_t maxBrightness = kDefaultMaxBright) {
    maxBrightness_ = maxBrightness;
    initialized_ = true;
    writeColor({0, 0, 0});
  }

  void setMaxBrightness(uint8_t maxBrightness) { maxBrightness_ = maxBrightness; }
  uint8_t maxBrightness() const { return maxBrightness_; }

  void triggerFeedPulse(uint32_t nowMs) {
    feedPulseStartMs_ = nowMs;
    feedPulseActive_ = true;
  }

  void triggerFountainPulse(uint32_t nowMs) {
    fountainPulseStartMs_ = nowMs;
    fountainPulseActive_ = true;
  }

  /**
   * Advances the breathing LED state. Returns true if a new color frame was emitted.
   * Safe to call from Core 0 loop at any cadence; internally throttles to ~25 Hz
   * unless displaySleeping transitions (which updates immediately).
   */
  bool update(uint32_t nowMs, const AmbientState &state) {
    if (!initialized_) begin();

    if (state.displaySleeping || !state.enabled) {
      if (lastColor_.r != 0 || lastColor_.g != 0 || lastColor_.b != 0 || !wasSleeping_) {
        wasSleeping_ = true;
        lastUpdateMs_ = nowMs;
        writeColor({0, 0, 0});
        return true;
      }
      return false;
    }

    if (!wasSleeping_ && hasUpdated_ &&
        static_cast<uint32_t>(nowMs - lastUpdateMs_) < kUpdateIntervalMs) {
      return false;
    }

    wasSleeping_ = false;
    hasUpdated_ = true;
    lastUpdateMs_ = nowMs;

    const RgbColor c = computeColor(nowMs, state);
    writeColor(c);
    return true;
  }

  /** Pure color computation (deterministic given nowMs + state + active pulses). */
  RgbColor computeColor(uint32_t nowMs, const AmbientState &state) {
    if (state.displaySleeping || !state.enabled) {
      return {0, 0, 0};
    }

    // 1. Base palette from dayPhase in [0..4):
    //    0..1 warm dawn, 1..2 cyan/aqua day, 2..3 amber dusk, 3..4 deep indigo night
    float phase = std::fmod(state.dayPhase, 4.0f);
    if (phase < 0.0f) phase += 4.0f;

    float baseR = 0.0f, baseG = 0.0f, baseB = 0.0f;
    if (phase < 1.0f) {
      // Warm dawn: coral/peach -> warm gold
      const float t = phase;
      baseR = lerp(255.0f, 255.0f, t);
      baseG = lerp(110.0f, 175.0f, t);
      baseB = lerp(55.0f,  95.0f,  t);
    } else if (phase < 2.0f) {
      // Aqua / cyan day
      const float t = phase - 1.0f;
      baseR = lerp(30.0f,  20.0f,  t);
      baseG = lerp(215.0f, 240.0f, t);
      baseB = lerp(235.0f, 255.0f, t);
    } else if (phase < 3.0f) {
      // Amber dusk: warm orange -> deep magenta-amber
      const float t = phase - 2.0f;
      baseR = lerp(255.0f, 210.0f, t);
      baseG = lerp(145.0f, 75.0f,  t);
      baseB = lerp(35.0f,  90.0f,  t);
    } else {
      // Deep indigo night (dimmer feel)
      const float t = phase - 3.0f;
      baseR = lerp(42.0f,  30.0f,  t);
      baseG = lerp(36.0f,  28.0f,  t);
      baseB = lerp(165.0f, 140.0f, t);
    }

    // 2. Smooth breathing envelope (period ~5.2 s)
    constexpr float kTwoPi = 6.2831853f;
    const float breathAngle = (static_cast<float>(nowMs % 5200u) / 5200.0f) * kTwoPi;
    float breath = 0.55f + 0.45f * (0.5f + 0.5f * std::sin(breathAngle));

    // 3. Weather modulation
    if (state.isSnowing) {
      // Icy pale-cyan shimmer
      const float shimmer = 0.5f + 0.5f * std::sin((static_cast<float>(nowMs % 1800u) / 1800.0f) * kTwoPi);
      const float mix = 0.35f + 0.25f * shimmer;
      baseR = lerp(baseR, 190.0f, mix);
      baseG = lerp(baseG, 235.0f, mix);
      baseB = lerp(baseB, 255.0f, mix);
    } else if (state.isRaining) {
      // Cool blue-teal rain ripple
      const float ripple = 0.5f + 0.5f * std::sin((static_cast<float>(nowMs % 2400u) / 2400.0f) * kTwoPi);
      const float mix = 0.40f + 0.20f * ripple;
      baseR = lerp(baseR, 25.0f,  mix);
      baseG = lerp(baseG, 130.0f, mix);
      baseB = lerp(baseB, 255.0f, mix);
    }

    // 4. Event pulses (feed: warm emerald-gold glow; fountain: bright aqua-white surge)
    if (feedPulseActive_) {
      const uint32_t age = nowMs - feedPulseStartMs_;
      if (age >= kPulseDurationMs) {
        feedPulseActive_ = false;
      } else {
        const float env = std::sin((static_cast<float>(age) / static_cast<float>(kPulseDurationMs)) * 3.1415926f);
        baseR = lerp(baseR, 255.0f, 0.70f * env);
        baseG = lerp(baseG, 220.0f, 0.70f * env);
        baseB = lerp(baseB, 70.0f,  0.70f * env);
        breath = lerp(breath, 1.0f, env);
      }
    }

    if (fountainPulseActive_) {
      const uint32_t age = nowMs - fountainPulseStartMs_;
      if (age >= kPulseDurationMs) {
        fountainPulseActive_ = false;
      } else {
        const float env = std::sin((static_cast<float>(age) / static_cast<float>(kPulseDurationMs)) * 3.1415926f);
        baseR = lerp(baseR, 110.0f, 0.75f * env);
        baseG = lerp(baseG, 245.0f, 0.75f * env);
        baseB = lerp(baseB, 255.0f, 0.75f * env);
        breath = lerp(breath, 1.0f, env);
      }
    }

    const float scale = (static_cast<float>(maxBrightness_) / 255.0f) * breath;
    return {
        clampU8(baseR * scale),
        clampU8(baseG * scale),
        clampU8(baseB * scale),
    };
  }

  RgbColor lastColor() const { return lastColor_; }
  uint8_t lastR() const { return lastColor_.r; }
  uint8_t lastG() const { return lastColor_.g; }
  uint8_t lastB() const { return lastColor_.b; }

 private:
  static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
  static inline uint8_t clampU8(float v) {
    if (v <= 0.0f) return 0;
    if (v >= 255.0f) return 255;
    return static_cast<uint8_t>(v + 0.5f);
  }

  void writeColor(RgbColor c) {
    lastColor_ = c;
#if !defined(AQUARIUM_HOST_SIM) && defined(ARDUINO)
    neopixelWrite(PIN_RGB_LED, c.r, c.g, c.b);
#endif
  }

  bool initialized_ = false;
  bool hasUpdated_ = false;
  bool wasSleeping_ = false;
  uint8_t maxBrightness_ = kDefaultMaxBright;
  uint32_t lastUpdateMs_ = 0;

  bool feedPulseActive_ = false;
  uint32_t feedPulseStartMs_ = 0;
  bool fountainPulseActive_ = false;
  uint32_t fountainPulseStartMs_ = 0;

  RgbColor lastColor_ = {0, 0, 0};
};

}  // namespace ambientLed
