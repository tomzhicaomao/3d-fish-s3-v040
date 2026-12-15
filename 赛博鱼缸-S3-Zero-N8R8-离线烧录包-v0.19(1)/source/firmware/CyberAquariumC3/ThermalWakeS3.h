#pragma once
#include <cstdint>
#include "BoardProfile.h"

#if !defined(AQUARIUM_HOST_SIM) && defined(ARDUINO)
#include <Arduino.h>
#endif

/**
 * Wi-Fi Thermal Sleep & GPIO0 Short-Press Wake State Machine (P2).
 *
 * - Boot window: 5 minutes (300,000 ms) initial Studio tuning window after boot.
 * - Sleep condition: thermalSleepEnabled && !inManualWakeWindow && bootWindowElapsed &&
 *                    ntpDone && (weatherDone || !weatherEnabled) -> WifiPowerState::Sleeping.
 * - Short-press wake on GPIO0 (active-low): 40 ms <= duration <= 1200 ms.
 *   Ignores < 40 ms bounce and > 1200 ms long press (never interferes with boot/reset).
 * - Short-press opens a 10-minute (600,000 ms) active Studio window; any HTTP request renews it.
 * - 100% deterministic and host-compilable for unit testing.
 */
namespace thermalWake {

enum class WifiPowerState : uint8_t {
  AwakeBoot = 0,
  AwakeManual = 1,
  Sleeping = 2,
};

struct ThermalWakeAction {
  bool shouldDisableWifi = false;
  bool shouldEnableWifi = false;
  bool wokeByButton = false;
  WifiPowerState state = WifiPowerState::AwakeBoot;
};

class ThermalWakeController {
 public:
  static constexpr uint32_t kBootWindowMs       = 300000u;  // 5 minutes
  static constexpr uint32_t kManualWakeWindowMs = 600000u;  // 10 minutes
  static constexpr uint32_t kShortPressMinMs    = 40u;      // debounce floor
  static constexpr uint32_t kShortPressMaxMs    = 1200u;    // ignore long-press

  bool thermalSleepEnabled = false;

  void begin(uint32_t bootMs, bool enabled) {
    thermalSleepEnabled = enabled;
    bootStartMs_ = bootMs;
    bootWindowDone_ = false;
    state_ = WifiPowerState::AwakeBoot;
    manualWindowActive_ = false;
    manualWakeUntilMs_ = 0;
    pressing_ = false;
    pressStartMs_ = 0;
    initialized_ = true;
  }

  /** Updates the thermal sleep enable flag at runtime (e.g., from /api/wifi/thermal). */
  ThermalWakeAction setThermalSleepEnabled(bool enabled, uint32_t nowMs) {
    ThermalWakeAction action;
    thermalSleepEnabled = enabled;
    if (!thermalSleepEnabled && state_ == WifiPowerState::Sleeping) {
      state_ = WifiPowerState::AwakeManual;
      manualWindowActive_ = false;
      action.shouldEnableWifi = true;
    } else if (thermalSleepEnabled && state_ == WifiPowerState::AwakeManual && !manualWindowActive_) {
      // Give the user a fresh 10-min window if they toggle thermal sleep on while manually awake.
      openManualWindow(nowMs);
    }
    action.state = state_;
    return action;
  }

  /** Renews the 10-minute active Studio window whenever an HTTP request arrives. */
  void notifyHttpActivity(uint32_t nowMs) {
    if (!initialized_) begin(nowMs, thermalSleepEnabled);
    if (state_ != WifiPowerState::Sleeping) {
      openManualWindow(nowMs);
      state_ = WifiPowerState::AwakeManual;
    }
  }

  /**
   * Advances the state machine.
   * @param nowMs          Monotonic millisecond timestamp (e.g. millis()).
   * @param buttonPressed  True while GPIO0 (or optional GPIO11) is physically pressed (active-low).
   * @param ntpDone        True once NTP time sync has succeeded.
   * @param weatherDone    True once initial weather sync has succeeded.
   * @param weatherEnabled True if weather sync is enabled in user settings.
   */
  ThermalWakeAction step(uint32_t nowMs,
                         bool buttonPressed,
                         bool ntpDone,
                         bool weatherDone,
                         bool weatherEnabled) {
    if (!initialized_) begin(nowMs, thermalSleepEnabled);

    ThermalWakeAction action;

    // 1. Track 5-minute boot window (latched once elapsed so 49-day rollover never re-opens it)
    if (!bootWindowDone_ && static_cast<uint32_t>(nowMs - bootStartMs_) >= kBootWindowMs) {
      bootWindowDone_ = true;
    }

    // 2. Short-press button edge detector (40 ms .. 1200 ms)
    bool validShortPress = false;
    if (buttonPressed) {
      if (!pressing_) {
        pressing_ = true;
        pressStartMs_ = nowMs;
      }
    } else if (pressing_) {
      const uint32_t duration = static_cast<uint32_t>(nowMs - pressStartMs_);
      pressing_ = false;
      if (duration >= kShortPressMinMs && duration <= kShortPressMaxMs) {
        validShortPress = true;
      }
    }

    if (validShortPress) {
      openManualWindow(nowMs);
      action.wokeByButton = true;
      if (state_ == WifiPowerState::Sleeping) {
        state_ = WifiPowerState::AwakeManual;
        action.shouldEnableWifi = true;
        action.state = state_;
        return action;
      }
      state_ = WifiPowerState::AwakeManual;
    }

    // 3. Evaluate 10-minute manual wake window expiry
    bool inManualWakeWindow = false;
    if (manualWindowActive_) {
      if (static_cast<int32_t>(manualWakeUntilMs_ - nowMs) > 0) {
        inManualWakeWindow = true;
      } else {
        manualWindowActive_ = false;
      }
    }

    // 4. Evaluate sleep / wake transitions
    if (!thermalSleepEnabled) {
      if (state_ == WifiPowerState::Sleeping) {
        state_ = WifiPowerState::AwakeManual;
        action.shouldEnableWifi = true;
      }
      action.state = state_;
      return action;
    }

    const bool syncReady = ntpDone && (weatherDone || !weatherEnabled);
    if (state_ != WifiPowerState::Sleeping && bootWindowDone_ && !inManualWakeWindow && syncReady) {
      state_ = WifiPowerState::Sleeping;
      action.shouldDisableWifi = true;
    }

    action.state = state_;
    return action;
  }

  WifiPowerState state() const { return state_; }
  bool isWifiSleeping() const { return state_ == WifiPowerState::Sleeping; }
  bool bootWindowElapsed() const { return bootWindowDone_; }

  uint32_t remainingWakeMs(uint32_t nowMs) const {
    if (state_ == WifiPowerState::Sleeping) return 0;
    if (manualWindowActive_) {
      const int32_t rem = static_cast<int32_t>(manualWakeUntilMs_ - nowMs);
      return rem > 0 ? static_cast<uint32_t>(rem) : 0;
    }
    if (!bootWindowDone_) {
      const uint32_t elapsed = static_cast<uint32_t>(nowMs - bootStartMs_);
      return elapsed < kBootWindowMs ? (kBootWindowMs - elapsed) : 0;
    }
    return 0;
  }

#if !defined(AQUARIUM_HOST_SIM) && defined(ARDUINO)
  static void initWakePins() {
    pinMode(PIN_WAKE_BTN, INPUT_PULLUP);
    if (PIN_WAKE_BTN_ALT >= 0) {
      pinMode(PIN_WAKE_BTN_ALT, INPUT_PULLUP);
    }
  }

  static bool readWakeButtonPressed() {
    bool pressed = (digitalRead(PIN_WAKE_BTN) == LOW);
    if (PIN_WAKE_BTN_ALT >= 0 && digitalRead(PIN_WAKE_BTN_ALT) == LOW) {
      pressed = true;
    }
    return pressed;
  }
#endif

 private:
  void openManualWindow(uint32_t nowMs) {
    manualWindowActive_ = true;
    manualWakeUntilMs_ = nowMs + kManualWakeWindowMs;
  }

  bool initialized_ = false;
  uint32_t bootStartMs_ = 0;
  bool bootWindowDone_ = false;

  WifiPowerState state_ = WifiPowerState::AwakeBoot;
  bool manualWindowActive_ = false;
  uint32_t manualWakeUntilMs_ = 0;

  bool pressing_ = false;
  uint32_t pressStartMs_ = 0;
};

}  // namespace thermalWake
