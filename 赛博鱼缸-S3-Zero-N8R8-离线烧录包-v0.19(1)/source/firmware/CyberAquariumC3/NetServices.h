#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <time.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// ── NVS diff-before-write helpers (avoid unnecessary Flash wear) ──────────────
inline bool nvsPutBoolIfChanged(Preferences &prefs, const char *key, bool val) {
  if (!prefs.isKey(key) || prefs.getBool(key, !val) != val) {
    prefs.putBool(key, val);
    return true;
  }
  return false;
}

inline bool nvsPutUCharIfChanged(Preferences &prefs, const char *key, uint8_t val) {
  const uint8_t sentinel = static_cast<uint8_t>(val ^ 0xFFu);
  if (!prefs.isKey(key) || prefs.getUChar(key, sentinel) != val) {
    prefs.putUChar(key, val);
    return true;
  }
  return false;
}

inline bool nvsPutIntIfChanged(Preferences &prefs, const char *key, int32_t val) {
  const int32_t sentinel = (val == INT32_MIN) ? 0 : (val - 1);
  if (!prefs.isKey(key) || prefs.getInt(key, sentinel) != val) {
    prefs.putInt(key, val);
    return true;
  }
  return false;
}

inline bool nvsPutFloatIfChanged(Preferences &prefs, const char *key, float val) {
  if (!prefs.isKey(key) || std::fabs(prefs.getFloat(key, val + 1.0f) - val) > 1e-5f) {
    prefs.putFloat(key, val);
    return true;
  }
  return false;
}

inline bool nvsPutStringIfChanged(Preferences &prefs, const char *key, const String &val) {
  if (!prefs.isKey(key) || prefs.getString(key, "") != val) {
    prefs.putString(key, val);
    return true;
  }
  return false;
}

/**
 * Manages STA/AP smart Wi-Fi provisioning, async non-blocking Wi-Fi scanning,
 * mDNS (cyberfish.local), NTP time sync, day/night rhythm, scheduled display sleep,
 * thermal RF sleep coordination, and Open-Meteo weather sync on Core 0.
 */
class NetServices {
 public:
  enum class WifiScanState : uint8_t { Idle = 0, Scanning = 1, Done = 2 };

  struct ScannedNetwork {
    String ssid;
    int32_t rssi = -100;
    bool secure = false;
  };

  static constexpr size_t kMaxScanResults = 12;
  static constexpr uint32_t kScanTimeoutMs = 12000;
  static constexpr uint32_t kWeatherTimeoutMs = 2500;

  bool staConnected = false;
  bool apActive = false;
  bool mdnsReady = false;
  bool timeSynced = false;
  String staSsid;
  String staPass;
  String apName;
  String apPass = "12345678";

  // User-configurable desktop ornament settings
  bool showClock = true;
  bool dayNightEnabled = true;
  bool weatherEnabled = true;
  bool sleepEnabled = false;
  uint8_t sleepStartHour = 23;
  uint8_t sleepEndHour = 7;
  bool displaySleeping = false;

  // Weather state (Open-Meteo WMO code)
  String cityName = "Beijing";
  float cityLat = 39.9042f;
  float cityLon = 116.4074f;
  int weatherCode = -1;
  float temperatureC = 0.0f;
  bool isRaining = false;
  bool isSnowing = false;
  uint32_t lastWeatherSyncMs = 0;

  // Thermal sleep coordination (Core 0)
  bool weatherSyncDone = false;
  bool wifiThermalSleep = false;
  bool wifiSleeping = false;

  // Async non-blocking Wi-Fi scan state machine
  WifiScanState scanState = WifiScanState::Idle;
  std::vector<ScannedNetwork> scannedNetworks;
  uint32_t scanStartedMs = 0;

  // Pending async STA reconnect trigger
  bool pendingReconnect = false;
  uint32_t pendingReconnectAt = 0;

  void loadConfig(Preferences &prefs, const char *apPrefix) {
    const uint64_t id = ESP.getEfuseMac();
    char buf[32];
    snprintf(buf, sizeof(buf), "%s-%04X", apPrefix, static_cast<unsigned>(id & 0xffff));
    apName = buf;

    staSsid = prefs.getString("w_ssid", "");
    staPass = prefs.getString("w_pass", "");
    showClock = prefs.getBool("d_clk", true);
    dayNightEnabled = prefs.getBool("d_dn", true);
    weatherEnabled = prefs.getBool("d_wth", true);
    sleepEnabled = prefs.getBool("d_slp", false);
    sleepStartHour = prefs.getUChar("d_ss", 23);
    sleepEndHour = prefs.getUChar("d_se", 7);
    cityName = prefs.getString("w_city", "Beijing");
    cityLat = prefs.getFloat("w_lat", 39.9042f);
    cityLon = prefs.getFloat("w_lon", 116.4074f);
    wifiThermalSleep = prefs.getBool("w_therm", false);
    weatherSyncDone = !weatherEnabled;
  }

  void saveWifi(Preferences &prefs, const String &ssid, const String &pass) {
    staSsid = ssid;
    staPass = pass;
    nvsPutStringIfChanged(prefs, "w_ssid", staSsid);
    nvsPutStringIfChanged(prefs, "w_pass", staPass);
  }

  void clearWifi(Preferences &prefs) {
    staSsid = "";
    staPass = "";
    if (prefs.isKey("w_ssid")) prefs.remove("w_ssid");
    if (prefs.isKey("w_pass")) prefs.remove("w_pass");
  }

  void saveOrnamentConfig(Preferences &prefs) {
    nvsPutBoolIfChanged(prefs, "d_clk", showClock);
    nvsPutBoolIfChanged(prefs, "d_dn", dayNightEnabled);
    nvsPutBoolIfChanged(prefs, "d_wth", weatherEnabled);
    nvsPutBoolIfChanged(prefs, "d_slp", sleepEnabled);
    nvsPutUCharIfChanged(prefs, "d_ss", sleepStartHour);
    nvsPutUCharIfChanged(prefs, "d_se", sleepEndHour);
    nvsPutStringIfChanged(prefs, "w_city", cityName);
    nvsPutFloatIfChanged(prefs, "w_lat", cityLat);
    nvsPutFloatIfChanged(prefs, "w_lon", cityLon);
    nvsPutBoolIfChanged(prefs, "w_therm", wifiThermalSleep);
    if (!weatherEnabled) weatherSyncDone = true;
  }

  void saveThermalSleep(Preferences &prefs, bool enabled) {
    wifiThermalSleep = enabled;
    nvsPutBoolIfChanged(prefs, "w_therm", wifiThermalSleep);
  }

  bool begin() {
    staConnected = false;
    apActive = false;
    mdnsReady = false;
    wifiSleeping = false;
    scanState = WifiScanState::Idle;

    if (staSsid.length() > 0) {
      WiFi.mode(WIFI_STA);
      WiFi.setHostname("cyberfish");
      WiFi.begin(staSsid.c_str(), staPass.c_str());
      const uint32_t start = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - start < 9000) {
        delay(200);
      }
      if (WiFi.status() == WL_CONNECTED) {
        staConnected = true;
        startMdns();
        startNtp();
        return true;
      }
    }

    // Fallback to AP+STA so user can scan and configure home Wi-Fi
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP_STA);
    const IPAddress ip(192, 168, 4, 1), mask(255, 255, 255, 0);
    apActive = WiFi.softAPConfig(ip, ip, mask) &&
               WiFi.softAP(apName.c_str(), apPass.c_str(), 1, false, 4);
    if (apActive) startMdns();
    return apActive || staConnected;
  }

  void scheduleReconnect(uint32_t delayMs = 800) {
    pendingReconnect = true;
    pendingReconnectAt = millis() + delayMs;
  }

  // ── Async Non-Blocking Wi-Fi Scan State Machine ─────────────────────────────
  bool triggerAsyncScan() {
    if (wifiSleeping) return false;
    if (scanState == WifiScanState::Scanning) return true;

    const wifi_mode_t mode = WiFi.getMode();
    if (mode == WIFI_OFF) return false;
    if (mode == WIFI_AP) {
      WiFi.mode(WIFI_AP_STA);
    }

    WiFi.scanDelete();
    const int16_t rc = WiFi.scanNetworks(true, false);
    if (rc == WIFI_SCAN_RUNNING || rc >= 0) {
      scanState = WifiScanState::Scanning;
      scanStartedMs = millis();
      return true;
    }
    return false;
  }

  void pollAsyncScan() {
    if (wifiSleeping || scanState != WifiScanState::Scanning) return;

    const int16_t n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) {
      if (millis() - scanStartedMs > kScanTimeoutMs) {
        WiFi.scanDelete();
        scanState = WifiScanState::Done;
      }
      return;
    }

    if (n >= 0) {
      std::vector<ScannedNetwork> found;
      found.reserve(static_cast<size_t>(n));
      for (int16_t i = 0; i < n; ++i) {
        const String ssid = WiFi.SSID(i);
        if (ssid.isEmpty()) continue;
        const int32_t rssi = WiFi.RSSI(i);
        const bool secure = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);

        bool merged = false;
        for (auto &existing : found) {
          if (existing.ssid == ssid) {
            if (rssi > existing.rssi) {
              existing.rssi = rssi;
              existing.secure = secure;
            }
            merged = true;
            break;
          }
        }
        if (!merged) {
          found.push_back(ScannedNetwork{ssid, rssi, secure});
        }
      }

      std::sort(found.begin(), found.end(),
                [](const ScannedNetwork &a, const ScannedNetwork &b) {
                  return a.rssi > b.rssi;
                });
      if (found.size() > kMaxScanResults) {
        found.resize(kMaxScanResults);
      }
      scannedNetworks = std::move(found);
      WiFi.scanDelete();
      scanState = WifiScanState::Done;
      return;
    }

    // WIFI_SCAN_FAILED or unexpected negative code
    WiFi.scanDelete();
    scanState = WifiScanState::Done;
  }

  String scanResultJson() {
    if (!wifiSleeping) {
      if (scanState == WifiScanState::Idle) {
        triggerAsyncScan();
      } else if (scanState == WifiScanState::Scanning) {
        pollAsyncScan();
      }
    }

    String out;
    out.reserve(64 + scannedNetworks.size() * 64);
    out += "{\"status\":\"";
    out += (scanState == WifiScanState::Scanning) ? "scanning" : "done";
    out += "\",\"networks\":[";
    for (size_t i = 0; i < scannedNetworks.size(); ++i) {
      if (i > 0) out += ',';
      out += "{\"ssid\":";
      out += escapeJsonString(scannedNetworks[i].ssid);
      out += ",\"rssi\":";
      out += String(scannedNetworks[i].rssi);
      out += ",\"secure\":";
      out += scannedNetworks[i].secure ? "true" : "false";
      out += '}';
    }
    out += "]}";
    return out;
  }

  // ── Thermal Sleep Coordination ──────────────────────────────────────────────
  void enterWifiThermalSleep() {
    if (wifiSleeping) return;
    if (scanState == WifiScanState::Scanning) {
      WiFi.scanDelete();
      scanState = WifiScanState::Idle;
    }
    MDNS.end();
    mdnsReady = false;
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true, false);
    WiFi.mode(WIFI_OFF);
    staConnected = false;
    apActive = false;
    pendingReconnect = false;
    wifiSleeping = true;
  }

  bool wakeWifiFromThermalSleep() {
    if (!wifiSleeping && (staConnected || apActive)) return true;
    wifiSleeping = false;
    return begin();
  }

  bool canEnterThermalSleep() const {
    if (!wifiThermalSleep || wifiSleeping) return false;
    if (!staConnected) return false;
    return timeSynced && (weatherSyncDone || !weatherEnabled);
  }

  void update() {
    if (wifiSleeping) return;

    pollAsyncScan();

    if (pendingReconnect && static_cast<int32_t>(millis() - pendingReconnectAt) >= 0) {
      pendingReconnect = false;
      begin();
    }

    if (staConnected && WiFi.status() != WL_CONNECTED) {
      staConnected = false;
    } else if (!staConnected && WiFi.status() == WL_CONNECTED) {
      staConnected = true;
      if (!mdnsReady) startMdns();
      startNtp();
    }

    if (staConnected && !timeSynced) {
      struct tm tmInfo;
      if (getLocalTime(&tmInfo, 5)) {
        timeSynced = true;
      }
    }

    if (!weatherEnabled) {
      weatherSyncDone = true;
    } else if (staConnected) {
      const uint32_t now = millis();
      if (lastWeatherSyncMs == 0 || now - lastWeatherSyncMs > 1800000UL) {
        if (lastWeatherSyncMs == 0 && now < 4000) return;
        syncWeather();
        lastWeatherSyncMs = now;
      }
    }
  }

  /** Returns local hour [0..23] and minute [0..59]; returns false if NTP not synced. */
  bool localClock(int &hour, int &minute, int &second) const {
    if (!timeSynced) return false;
    struct tm tmInfo;
    if (!getLocalTime(&tmInfo, 0)) return false;
    hour = tmInfo.tm_hour;
    minute = tmInfo.tm_min;
    second = tmInfo.tm_sec;
    return true;
  }

  /** Evaluates whether display should be in scheduled sleep right now. */
  bool shouldSleepNow() const {
    if (!sleepEnabled) return false;
    int h = 0, m = 0, s = 0;
    if (!localClock(h, m, s)) return false;
    if (sleepStartHour == sleepEndHour) return false;
    if (sleepStartHour < sleepEndHour) {
      return h >= sleepStartHour && h < sleepEndHour;
    }
    return h >= sleepStartHour || h < sleepEndHour;
  }

  /**
   * Returns day-night phase in [0..4):
   * 0..1 dawn, 1..2 day, 2..3 dusk, 3..4 deep night.
   * Defaults to midday (1.5) if disabled or unsynced.
   */
  float dayPhase() const {
    if (!dayNightEnabled) return 1.5f;
    int h = 0, m = 0, s = 0;
    if (!localClock(h, m, s)) return 1.5f;
    const float hr = h + m / 60.0f;
    if (hr >= 5.0f && hr < 8.0f) return (hr - 5.0f) / 3.0f;            // 0..1 dawn
    if (hr >= 8.0f && hr < 17.0f) return 1.0f + (hr - 8.0f) / 9.0f;    // 1..2 day
    if (hr >= 17.0f && hr < 20.0f) return 2.0f + (hr - 17.0f) / 3.0f;  // 2..3 dusk
    const float nightH = hr >= 20.0f ? (hr - 20.0f) : (hr + 4.0f);
    return 3.0f + nightH / 9.0f;                                        // 3..4 night
  }

  String currentIp() const {
    if (wifiSleeping) return "SLEEP";
    if (staConnected) return WiFi.localIP().toString();
    if (apActive) return WiFi.softAPIP().toString();
    return "--";
  }

 private:
  static String escapeJsonString(const String &src) {
    String out;
    out.reserve(src.length() + 4);
    out += '"';
    for (size_t i = 0; i < src.length(); ++i) {
      const char c = src[i];
      if (c == '"' || c == '\\') {
        out += '\\';
        out += c;
      } else if (static_cast<uint8_t>(c) >= 0x20) {
        out += c;
      }
    }
    out += '"';
    return out;
  }

  void startMdns() {
    MDNS.end();
    mdnsReady = MDNS.begin("cyberfish");
    if (mdnsReady) MDNS.addService("http", "tcp", 80);
  }

  void startNtp() {
    configTzTime("CST-8", "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
  }

  // Runs strictly on Core 0 via update() with bounded connect/read timeouts.
  void syncWeather() {
    if (wifiSleeping || !staConnected) {
      weatherSyncDone = true;
      return;
    }
    HTTPClient http;
    char url[192];
    snprintf(url, sizeof(url),
             "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current_weather=true",
             cityLat, cityLon);
    http.setConnectTimeout(kWeatherTimeoutMs);
    http.setTimeout(kWeatherTimeoutMs);
    if (!http.begin(url)) {
      weatherSyncDone = true;
      return;
    }
    const int code = http.GET();
    if (code == 200) {
      const String body = http.getString();
      const int cwIdx = body.indexOf("\"current_weather\"");
      if (cwIdx >= 0) {
        const int tIdx = body.indexOf("\"temperature\":", cwIdx);
        if (tIdx > 0) temperatureC = body.substring(tIdx + 14).toFloat();
        const int wIdx = body.indexOf("\"weathercode\":", cwIdx);
        if (wIdx > 0) {
          weatherCode = body.substring(wIdx + 14).toInt();
          isRaining = (weatherCode >= 51 && weatherCode <= 67) ||
                      (weatherCode >= 80 && weatherCode <= 82) ||
                      (weatherCode >= 95 && weatherCode <= 99);
          isSnowing = (weatherCode >= 71 && weatherCode <= 77) ||
                      (weatherCode >= 85 && weatherCode <= 86);
        }
      }
    }
    http.end();
    weatherSyncDone = true;
  }
};
