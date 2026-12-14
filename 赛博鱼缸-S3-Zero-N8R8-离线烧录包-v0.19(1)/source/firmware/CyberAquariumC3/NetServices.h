#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <time.h>

/**
 * Manages STA/AP smart Wi-Fi provisioning, mDNS (cyberfish.local),
 * NTP time sync, day/night rhythm, scheduled display sleep, and Open-Meteo weather sync.
 */
class NetServices {
 public:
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
  }

  void saveWifi(Preferences &prefs, const String &ssid, const String &pass) {
    staSsid = ssid;
    staPass = pass;
    prefs.putString("w_ssid", staSsid);
    prefs.putString("w_pass", staPass);
  }

  void clearWifi(Preferences &prefs) {
    staSsid = "";
    staPass = "";
    prefs.remove("w_ssid");
    prefs.remove("w_pass");
  }

  void saveOrnamentConfig(Preferences &prefs) {
    prefs.putBool("d_clk", showClock);
    prefs.putBool("d_dn", dayNightEnabled);
    prefs.putBool("d_wth", weatherEnabled);
    prefs.putBool("d_slp", sleepEnabled);
    prefs.putUChar("d_ss", sleepStartHour);
    prefs.putUChar("d_se", sleepEndHour);
    prefs.putString("w_city", cityName);
    prefs.putFloat("w_lat", cityLat);
    prefs.putFloat("w_lon", cityLon);
  }

  bool begin() {
    staConnected = false;
    apActive = false;
    mdnsReady = false;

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

  void update() {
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

    if (staConnected && weatherEnabled) {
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
    if (staConnected) return WiFi.localIP().toString();
    if (apActive) return WiFi.softAPIP().toString();
    return "--";
  }

 private:
  void startMdns() {
    MDNS.end();
    mdnsReady = MDNS.begin("cyberfish");
    if (mdnsReady) MDNS.addService("http", "tcp", 80);
  }

  void startNtp() {
    configTzTime("CST-8", "ntp.aliyun.com", "cn.pool.ntp.org", "pool.ntp.org");
  }

  void syncWeather() {
    HTTPClient http;
    char url[192];
    snprintf(url, sizeof(url),
             "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current_weather=true",
             cityLat, cityLon);
    http.setTimeout(2200);
    if (!http.begin(url)) return;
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
  }
};
