#include <new>
// CyberAquarium v0.40–v0.50 (ESP32-S3 Mainline: P1 Display/Bloom + P2 Ecosystem/Thermal)
// Target: Waveshare ESP32-S3-Zero N8R8 / N16R8 + 240x240 ST7789 SPI LCD + Prism.
// ESP32-C3 is frozen on the v0.30 branch; mainline is strictly ESP32-S3 dual-core.
// Core 1: Real-time physics, Boids, 240x240 rendering, Bloom & lock-free command consumption.
// Core 0: High-priority esp_lcd async DMA strip push + low-priority WebServer/Net/LED/Button/Flash.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <algorithm>
#include <cstring>

#include "BoardProfile.h"
#include "Aquarium.h"
#include "SceneCatalog.h"
#include "SymbolScene.h"
#include "DandelionScene.h"
#if !defined(AQUARIUM_S3_DUAL_OTA)
#include "BotanicalScene.h"
#include "PrismChaseScene.h"
#include "PlanetScene.h"
#endif
#include "CosmosScene.h"
#include "EarthMoonScene.h"
#include "SolarSystemScene.h"
#include "ReefScene.h"
#include "NetServices.h"
#include "CustomFishStore.h"
#include "EcoReefScene.h"
#include "EcoStorage.h"
#include "HolidayTreeScene.h"
#include "FrameTiming.h"
#include "FrameRefresh.h"
#include "InternalFrame.h"
#include "FullScreenFrame.h"
#include "DisplayDriverS3.h"
#include "AmbientLedS3.h"
#include "ThermalWakeS3.h"
#include "CommandQueue.h"
#include "ControlPageGzip.h"

constexpr int VIEW_SIZE = Aquarium::kSize;
constexpr int SCREEN_SIZE = fullScreenFrame::kScreenSize; // 240x240 native S3
static_assert(VIEW_SIZE == fullScreenFrame::kSceneSize, "S3 legacy scene canvas must match scaler");

// Plan A1: Single 240x240 RGB565 framebuffer in internal SRAM (115.2 KB) +
// DisplayDriverS3 2x 240x24 internal DMA ping-pong strips (23.04 KB).
InternalFrame frame(VIEW_SIZE, VIEW_SIZE);
displayS3::DisplayDriverS3 displayDriver;
ambientLed::AmbientLedS3 ambientLedCtrl;
thermalWake::ThermalWakeController thermalWakeCtrl;
coreCmd::CommandQueue<32> cmdQueue;

Aquarium aquarium;
reef::Scene completeReef;
NetServices netServices;
CustomFishStore customFishStore;
static ecoReef::Scene *ecoReefScenePtr = nullptr;
static holidayTree::Scene *holidayTreeScenePtr = nullptr;
#define ecoReefScene (*ecoReefScenePtr)
#define holidayTreeScene (*holidayTreeScenePtr)
cosmos::Scene cosmosScene;
earthmoon::Scene earthMoonScene;
solar::Scene solarSystemScene;
#if !defined(AQUARIUM_S3_DUAL_OTA)
prismChase::Scene jellyfishChaseScene;
planets::Scene planetScene;
#endif

EcoStorage ecoStorage;
EcoSaveScheduler ecoSaveSched;
EcoSnapshot latestEcoSnap{};
SemaphoreHandle_t ecoSnapMutex = nullptr;
SemaphoreHandle_t rosterMutex = nullptr;
SemaphoreHandle_t fbSnapMutex = nullptr;
SemaphoreHandle_t fbSnapDoneSem = nullptr;
uint16_t *fbSnapBuf = nullptr;
volatile bool fbSnapRequested = false;
String pendingRosterCsv;

const SceneInfo *activeScene = findScene(BOOT_SCENE_ID);
Preferences settings;
WebServer server(80);
bool preferencesReady = false;
bool frameReady = false;
FrameRefresh frameRefresh;
volatile bool wifiReady = false;

// Display & camera config (persisted via NVS diff-before-write)
bool inverted = true;
bool mirrored = false;
uint8_t rotation = 0;
uint8_t backlightPct = 100;
uint8_t spiMhz = SPI_SPEED_DEFAULT_MHZ;
uint8_t pwmKhz = BL_PWM_DEFAULT_KHZ;
uint8_t blackFloor = 10;
uint8_t lockFps = LOCK_FPS_DEFAULT; // 0=unlocked, 30, 60

// OTA state (Core 0)
bool otaHasError = false;
String otaErrorMsg;
volatile bool otaRebootPending = false;
volatile uint32_t otaRebootAt = 0;

// Overlay / feeding / timing state
volatile uint32_t infoUntil = 0;
volatile uint32_t testUntil = 0;
volatile bool testWasDrawn = false;
volatile bool infoWasDrawn = false;
uint32_t lastFeed = 0;
bool hasFed = false;
uint32_t lastFrameAt = 0;
uint32_t lastFrameUs = 0;
uint32_t fpsWindowAt = 0;
uint32_t frameCount = 0;
uint32_t lastLogAt = 0;
float measuredFps = 0.0f;
FrameTiming timing;
uint32_t lastSimUs = 0;

// Telemetry shared between Core 0 and Core 1
volatile uint32_t core1BusyUsAccum = 0;
volatile uint32_t core0BusyUsAccum = 0;
volatile float cachedCore0Pct = 0.0f;
volatile float cachedCore1Pct = 0.0f;
volatile uint32_t cachedDmaLargestFree = 0;
volatile float cachedChipTempC = 0.0f;

static uint32_t hostMicrosFn() { return static_cast<uint32_t>(micros()); }

static bool activeUntil(uint32_t deadline) {
  return deadline != 0 && static_cast<int32_t>(deadline - millis()) > 0;
}

static void applyBacklight(bool sleeping) {
  displayDriver.setBrightnessPct(backlightPct, sleeping);
}

static void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Accept");
}

static void sendError(int code, const char *message) {
  sendCorsHeaders();
  String json = "{\"ok\":false,\"error\":\"";
  json += message;
  json += "\"}";
  server.send(code, "application/json; charset=utf-8", json);
}

static void sendOk() {
  sendCorsHeaders();
  server.send(200, "application/json", "{\"ok\":true}");
}

static String jsonText(const char *value) {
  String result = "\"";
  for (const unsigned char *p = reinterpret_cast<const unsigned char *>(value); *p; ++p) {
    if (*p == '"' || *p == '\\') {
      result += '\\';
      result += static_cast<char>(*p);
    } else if (*p < 32) {
      char escaped[7];
      snprintf(escaped, sizeof(escaped), "\\u%04x", *p);
      result += escaped;
    } else {
      result += static_cast<char>(*p);
    }
  }
  result += '"';
  return result;
}

static void showInfo() {
  if (!frameReady) return;
  if (netServices.staConnected) {
    displayDriver.showWifiInfoCard(frame.getBuffer(), true,
                                   netServices.staSsid.c_str(),
                                   "cyberfish.local",
                                   netServices.currentIp().c_str());
  } else {
    displayDriver.showWifiInfoCard(frame.getBuffer(), false,
                                   wifiReady ? netServices.apName.c_str() : "Unavailable",
                                   wifiReady ? netServices.apPass.c_str() : "--",
                                   wifiReady ? netServices.currentIp().c_str() : "--");
  }
}

static void showTest() {
  if (!frameReady) return;
  displayDriver.showTestCard(frame.getBuffer());
}

static void startTest(uint32_t duration) {
  frameRefresh.invalidate();
  testUntil = millis() + duration;
  testWasDrawn = false;
  infoUntil = 0;
  infoWasDrawn = false;
}

static void startInfo() {
  frameRefresh.invalidate();
  infoUntil = millis() + 15000;
  infoWasDrawn = false;
  testUntil = 0;
  testWasDrawn = false;
  if (netServices.staConnected) {
    Serial.printf("Home Wi-Fi: %s / http://cyberfish.local / http://%s\n",
                  netServices.staSsid.c_str(), netServices.currentIp().c_str());
  } else {
    Serial.printf("Wi-Fi SSID: %s\n", netServices.apName.c_str());
    Serial.print("Wi-Fi password: ");
    Serial.println(netServices.apPass);
    Serial.println("Open http://192.168.4.1 while connected to this Wi-Fi.");
  }
}

static int applyFeedOnCore1(bool sinking = false) {
  if (!activeScene->feedEnabled) return -2;
  const uint32_t now = millis();
  if (hasFed && now - lastFeed < 800) return -1;
  int count = 0;
  if (activeScene->style == SceneStyle::EcoReef) {
    count = ecoReefScene.feed(sinking);
  } else {
    count = aquarium.feed();
  }
  if (count > 0) {
    hasFed = true;
    lastFeed = now;
    ambientLedCtrl.triggerFeedPulse(now);
    ecoSaveSched.markDirty();
  }
  return count;
}

static void publishEcoSnapshotToCore0() {
  if (!ecoSnapMutex) return;
  if (xSemaphoreTake(ecoSnapMutex, 0) == pdTRUE) {
    ecoReefScene.exportSnapshot(latestEcoSnap);
    xSemaphoreGive(ecoSnapMutex);
  }
}

static void drainCommandsOnCore1() {
  coreCmd::CoreCommand cmd;
  while (cmdQueue.pop(cmd)) {
    switch (cmd.type) {
      case coreCmd::CommandType::Feed:
        applyFeedOnCore1(cmd.u8a != 0);
        break;
      case coreCmd::CommandType::Fountain:
        ecoReefScene.triggerFountain();
        ambientLedCtrl.triggerFountainPulse(millis());
        break;
      case coreCmd::CommandType::SetDecor:
        ecoReefScene.setDecor(String(cmd.text), nullptr);
        frameRefresh.invalidate();
        break;
      case coreCmd::CommandType::SetTune:
        ecoReefScene.setTune(cmd.f1, cmd.f0, nullptr);
        frameRefresh.invalidate();
        break;
      case coreCmd::CommandType::SetEcoMode:
        ecoReefScene.setEcoMode(cmd.u8a);
        ecoSaveSched.markDirty();
        break;
      case coreCmd::CommandType::SetBoidCount:
        ecoReefScene.setBoidCount(cmd.u8a);
        ecoSaveSched.markDirty();
        break;
      case coreCmd::CommandType::SetCamera:
        blackFloor = cmd.u8b;
        lockFps = cmd.u8c;
        ecoReefScene.bioCanvas.setBlackFloor(blackFloor);
        frameRefresh.invalidate();
        break;
      case coreCmd::CommandType::SetScene: {
        const SceneInfo *selected = findScene(cmd.text);
        if (selected && selected != activeScene) {
          activeScene = selected;
          frameRefresh.invalidate();
          timing = FrameTiming{};
          measuredFps = 0.0f;
          frameCount = 0;
          fpsWindowAt = millis();
          lastFrameAt = millis();
          aquarium.setLayout(selected->fishCount, selected->marginX, selected->minY, selected->maxY,
                             selected->speedScale, false);
          testUntil = 0;
          infoUntil = 0;
          testWasDrawn = false;
          infoWasDrawn = false;
        }
        break;
      }
      case coreCmd::CommandType::SetRoster: {
        String csv;
        if (rosterMutex && xSemaphoreTake(rosterMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
          csv = pendingRosterCsv;
          xSemaphoreGive(rosterMutex);
        }
        if (!csv.isEmpty()) {
          ecoReefScene.applyRoster(csv, customFishStore, nullptr);
          frameRefresh.invalidate();
        }
        break;
      }
      case coreCmd::CommandType::HolidayFirework:
        holidayTreeScene.launchFirework(true);
        break;
      case coreCmd::CommandType::HolidayTheme:
        holidayTreeScene.theme = cmd.u8a;
        break;
      case coreCmd::CommandType::SetMirror:
        mirrored = cmd.u8a != 0;
        displayDriver.setRotationAndMirror(rotation, mirrored);
        frameRefresh.invalidate();
        break;
      case coreCmd::CommandType::SetRotation:
        rotation = cmd.u8a & 3u;
        displayDriver.setRotationAndMirror(rotation, mirrored);
        frameRefresh.invalidate();
        break;
      default:
        break;
    }
  }
}

static void configureRoutes() {
  auto touchActivity = []() {
    thermalWakeCtrl.notifyHttpActivity(millis());
  };

  server.on("/", HTTP_GET, [touchActivity]() {
    touchActivity();
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Vary", "Accept-Encoding");
    server.send_P(200, "text/html; charset=utf-8",
                  reinterpret_cast<const char *>(CONTROL_PAGE_GZIP), sizeof(CONTROL_PAGE_GZIP));
  });

  server.on("/api/fb", HTTP_GET, [touchActivity]() {
    touchActivity();
    if (!frameReady || !frame.getBuffer()) {
      server.send(503, "text/plain", "fb not ready");
      return;
    }
    const size_t totalBytes = static_cast<size_t>(SCREEN_SIZE) * SCREEN_SIZE * sizeof(uint16_t);
    const uint8_t *src = reinterpret_cast<const uint8_t *>(frame.getBuffer());
    bool locked = false;
    if (fbSnapMutex && fbSnapDoneSem && fbSnapBuf &&
        xSemaphoreTake(fbSnapMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
      locked = true;
      // Drain any stale completion token and request a tear-free end-of-frame snapshot from Core 1
      xSemaphoreTake(fbSnapDoneSem, 0);
      fbSnapRequested = true;
      if (xSemaphoreTake(fbSnapDoneSem, pdMS_TO_TICKS(150)) == pdTRUE) {
        src = reinterpret_cast<const uint8_t *>(fbSnapBuf);
      } else {
        fbSnapRequested = false;
      }
    }
    server.setContentLength(totalBytes);
    server.send(200, "application/octet-stream", "");
    WiFiClient client = server.client();
    size_t sent = 0;
    while (sent < totalBytes && client.connected()) {
      const size_t chunk = (totalBytes - sent > 4096u) ? 4096u : (totalBytes - sent);
      const size_t n = client.write(src + sent, chunk);
      if (n == 0) break;
      sent += n;
    }
    if (locked) xSemaphoreGive(fbSnapMutex);
  });

  server.on("/api/status", HTTP_GET, [touchActivity]() {
    touchActivity();
    char response[2048];
    const String sceneId = jsonText(activeScene->id);
    const String sceneName = jsonText(activeScene->name);
    const String staSsidJson = jsonText(netServices.staSsid.c_str());
    const String ipJson = jsonText(netServices.currentIp().c_str());
    const String cityJson = jsonText(netServices.cityName.c_str());
    const String decorJson = jsonText(ecoReefScene.activeDecorId());
    const bool isEco = activeScene->style == SceneStyle::EcoReef;
    const int fishCnt = isEco ? ecoReefScene.activeCount() : activeScene->fishCount;
    const int foodCnt = isEco ? ecoReefScene.activeFoodCount() : aquarium.activeFood();
    const unsigned long mealCnt = isEco ? ecoReefScene.meals : aquarium.meals;
    const char *ecoModeStr = (ecoReefScene.getEcoMode() == 1) ? "keeper" : "observer";

    snprintf(response, sizeof(response),
      "{\"ok\":true,\"fish_count\":%d,\"food_count\":%d,\"meals\":%lu,"
      "\"fps\":%.1f,\"free_heap\":%lu,\"uptime_ms\":%lu,\"rotation\":%u,"
      "\"inverted\":%s,\"mirror\":%s,\"wifi_ready\":%s,\"feed_enabled\":%s,\"scene_id\":%s,\"scene_name\":%s,"
      "\"sta_connected\":%s,\"sta_ssid\":%s,\"ip\":%s,\"mdns\":\"cyberfish.local\","
      "\"show_clock\":%s,\"day_night\":%s,\"weather_enabled\":%s,\"is_raining\":%s,\"temp_c\":%.1f,\"weather_code\":%d,"
      "\"sleep_enabled\":%s,\"sleep_start\":%u,\"sleep_end\":%u,\"tree_theme\":%u,\"city_name\":%s,"
      "\"brightness\":%u,\"decor_id\":%s,\"glow\":%.2f,\"speed\":%.2f,\"ota_ready\":true,"
      "\"firmware_version\":\"%s\",\"sim_ms\":%.2f,\"draw_ms\":%.2f,\"spi_ms\":%.2f,"
      "\"background_ms\":%.2f,\"animals_ms\":%.2f,\"dropped_ms\":%lu,"
      "\"p99_ms\":%.2f,\"jitter_p99_ms\":%.2f,\"dma_largest_free\":%lu,"
      "\"core0_pct\":%.1f,\"core1_pct\":%.1f,\"chip_temp_c\":%.1f,"
      "\"eco_mode\":\"%s\",\"boid_count\":%u,\"algae\":%.3f,"
      "\"black_floor\":%u,\"pwm_khz\":%u,\"spi_mhz\":%u,\"lock_fps\":%u,"
      "\"wifi_thermal_sleep\":%s,\"wifi_sleeping\":%s,"
      "\"stage_us\":{\"sim\":%.0f,\"bg\":%.0f,\"algae\":%.0f,\"animals\":%.0f,\"boids\":%.0f,"
      "\"particles\":%.0f,\"bloom\":%.0f,\"hud\":%.0f,\"dma_wait\":%.0f,\"total\":%.0f},"
      "\"board_name\":\"%s\",\"cpu_mhz\":%lu,\"flash_bytes\":%lu,\"psram_bytes\":%lu}",
      fishCnt, foodCnt, mealCnt,
      measuredFps, static_cast<unsigned long>(ESP.getFreeHeap()),
      static_cast<unsigned long>(millis()), rotation,
      inverted ? "true" : "false", mirrored ? "true" : "false", wifiReady ? "true" : "false",
      activeScene->feedEnabled ? "true" : "false",
      sceneId.c_str(), sceneName.c_str(),
      netServices.staConnected ? "true" : "false", staSsidJson.c_str(), ipJson.c_str(),
      netServices.showClock ? "true" : "false", netServices.dayNightEnabled ? "true" : "false",
      netServices.weatherEnabled ? "true" : "false", netServices.isRaining ? "true" : "false",
      netServices.temperatureC, netServices.weatherCode,
      netServices.sleepEnabled ? "true" : "false", netServices.sleepStartHour, netServices.sleepEndHour,
      holidayTreeScene.theme, cityJson.c_str(),
      backlightPct, decorJson.c_str(),
      ecoReefScene.glowScale, ecoReefScene.speedScale,
      FIRMWARE_VERSION, timing.simMs, timing.drawMs, timing.spiMs,
      timing.backgroundMs, timing.animalsMs, static_cast<unsigned long>(timing.droppedMs),
      timing.p99Ms, timing.jitterP99Ms, static_cast<unsigned long>(cachedDmaLargestFree),
      static_cast<double>(cachedCore0Pct), static_cast<double>(cachedCore1Pct), static_cast<double>(cachedChipTempC),
      ecoModeStr, static_cast<unsigned>(ecoReefScene.getBoidCount()), static_cast<double>(ecoReefScene.getAlgae()),
      static_cast<unsigned>(blackFloor), static_cast<unsigned>(displayDriver.backlightPwmKhz()),
      static_cast<unsigned>(displayDriver.spiMhz()), static_cast<unsigned>(lockFps),
      netServices.wifiThermalSleep ? "true" : "false",
      thermalWakeCtrl.isWifiSleeping() ? "true" : "false",
      static_cast<double>(timing.us[0]), static_cast<double>(timing.us[1]), static_cast<double>(timing.us[2]),
      static_cast<double>(timing.us[3]), static_cast<double>(timing.us[4]), static_cast<double>(timing.us[5]),
      static_cast<double>(timing.us[6]), static_cast<double>(timing.us[7]), static_cast<double>(timing.us[8]),
      static_cast<double>(timing.us[9]),
      BOARD_NAME, static_cast<unsigned long>(getCpuFrequencyMhz()),
      static_cast<unsigned long>(ESP.getFlashChipSize()), static_cast<unsigned long>(ESP.getPsramSize()));
    sendCorsHeaders();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", response);
  });

  server.on("/api/scenes", HTTP_GET, [touchActivity]() {
    touchActivity();
    String response;
    response.reserve(SCENE_COUNT * 320 + 128);
    response = "{\"ok\":true,\"active_scene_id\":";
    response += jsonText(activeScene->id);
    response += ",\"scenes\":[";
    for (size_t i = 0; i < SCENE_COUNT; ++i) {
      if (i) response += ',';
      response += "{\"id\":"; response += jsonText(SCENES[i].id);
      response += ",\"name\":"; response += jsonText(SCENES[i].name);
      response += ",\"description\":"; response += jsonText(SCENES[i].description);
      response += ",\"category\":"; response += jsonText(sceneCategory(SCENES[i]));
      response += ",\"animated\":"; response += sceneAnimated(SCENES[i]) ? "true" : "false";
      response += ",\"fish_count\":"; response += SCENES[i].fishCount;
      response += ",\"feed_enabled\":"; response += SCENES[i].feedEnabled ? "true" : "false";
      response += '}';
    }
    response += "]}";
    sendCorsHeaders();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", response);
  });

  server.on("/api/scene", HTTP_POST, [touchActivity]() {
    touchActivity();
    if (!server.hasArg("scene_id") || server.arg("scene_id").isEmpty()) {
      sendError(400, "请选择要切换的场景。"); return;
    }
    const SceneInfo *selected = findScene(server.arg("scene_id").c_str());
    if (!selected) { sendError(404, "场景不存在，请刷新场景列表。"); return; }
    if (preferencesReady) nvsPutStringIfChanged(settings, "scene", String(selected->id));
    cmdQueue.push(coreCmd::CoreCommand::makeSetScene(selected->id));
    sendCorsHeaders();
    server.send(200, "application/json", String("{\"ok\":true,\"scene_id\":") + jsonText(selected->id) + "}");
  });

  server.on("/api/feed", HTTP_POST, [touchActivity]() {
    touchActivity();
    if (!frameReady) { sendError(503, "画面缓存不足，请查看串口日志。"); return; }
    if (!activeScene->feedEnabled) { sendError(409, "当前场景不支持投喂，请切换到生态图鉴鱼缸或符号鱼缸。"); return; }
    const bool sinking = server.arg("type") == "sinking";
    cmdQueue.push(coreCmd::CoreCommand::makeFeed(sinking));
    sendOk();
  });

  server.on("/api/eco/fountain", HTTP_POST, [touchActivity]() {
    touchActivity();
    cmdQueue.push(coreCmd::CoreCommand::makeFountain());
    sendOk();
  });

  server.on("/api/eco/decor", HTTP_POST, [touchActivity]() {
    touchActivity();
    const String decor = server.arg("decor_id");
    if (decor.isEmpty()) { sendError(400, "缺少造景主题 decor_id。"); return; }
    if (preferencesReady) nvsPutStringIfChanged(settings, "eco_decor", decor);
    cmdQueue.push(coreCmd::CoreCommand::makeSetDecor(decor.c_str()));
    sendCorsHeaders();
    server.send(200, "application/json", String("{\"ok\":true,\"decor_id\":") + jsonText(decor.c_str()) + "}");
  });

  server.on("/api/eco/tune", HTTP_POST, [touchActivity]() {
    touchActivity();
    const float g = server.hasArg("glow") ? server.arg("glow").toFloat() : -1.0f;
    const float s = server.hasArg("speed") ? server.arg("speed").toFloat() : -1.0f;
    if (preferencesReady) {
      if (g >= 0.0f) nvsPutFloatIfChanged(settings, "eco_glow", g);
      if (s >= 0.0f) nvsPutFloatIfChanged(settings, "eco_spd", s);
    }
    cmdQueue.push(coreCmd::CoreCommand::makeSetTune(s, g));
    char out[96];
    snprintf(out, sizeof(out), "{\"ok\":true,\"glow\":%.2f,\"speed\":%.2f}",
             g >= 0.0f ? g : ecoReefScene.glowScale, s >= 0.0f ? s : ecoReefScene.speedScale);
    sendCorsHeaders();
    server.send(200, "application/json", out);
  });

  // --- New P2 Eco Mode Endpoint ---
  server.on("/api/eco/mode", HTTP_POST, [touchActivity]() {
    touchActivity();
    String m = server.arg("mode");
    m.toLowerCase();
    uint8_t modeVal = 0;
    if (m == "keeper" || m == "1") modeVal = 1;
    else if (m == "observer" || m == "0") modeVal = 0;
    else { sendError(400, "无效的生态模式，支持 observer 或 keeper。"); return; }
    if (preferencesReady) nvsPutUCharIfChanged(settings, "eco_mode", modeVal);
    cmdQueue.push(coreCmd::CoreCommand::makeSetEcoMode(modeVal));
    sendCorsHeaders();
    server.send(200, "application/json",
                String("{\"ok\":true,\"eco_mode\":\"") + (modeVal == 1 ? "keeper" : "observer") + "\"}");
  });

  // --- New P2 Boids Count Endpoint (0..20) ---
  server.on("/api/eco/boids", HTTP_POST, [touchActivity]() {
    touchActivity();
    if (!server.hasArg("count")) { sendError(400, "缺少群游数量参数 count (0..20)。"); return; }
    const int c = std::max(0, std::min(20, static_cast<int>(server.arg("count").toInt())));
    const uint8_t u8c = static_cast<uint8_t>(c);
    if (preferencesReady) nvsPutUCharIfChanged(settings, "eco_boids", u8c);
    cmdQueue.push(coreCmd::CoreCommand::makeSetBoidCount(u8c));
    sendCorsHeaders();
    server.send(200, "application/json", String("{\"ok\":true,\"boid_count\":") + String(u8c) + "}");
  });

  // --- New P1 Camera / Anti-Artifact Endpoint ---
  server.on("/api/camera", HTTP_POST, [touchActivity]() {
    touchActivity();
    uint8_t newPwm = pwmKhz;
    uint8_t newFloor = blackFloor;
    uint8_t newLock = lockFps;
    uint8_t newSpi = spiMhz;

    if (server.hasArg("pwm_khz")) {
      const int v = server.arg("pwm_khz").toInt();
      if (!isValidBacklightPwmKhz(static_cast<uint8_t>(v))) {
        sendError(400, "无效的 PWM 频率，支持 5 / 20 / 40 kHz。"); return;
      }
      newPwm = static_cast<uint8_t>(v);
    }
    if (server.hasArg("black_floor")) {
      const int v = server.arg("black_floor").toInt();
      if (v != 0 && v != 10 && v != 14) {
        sendError(400, "无效的纯黑门控档位，支持 0 / 10 / 14。"); return;
      }
      newFloor = static_cast<uint8_t>(v);
    }
    if (server.hasArg("lock_fps")) {
      const int v = server.arg("lock_fps").toInt();
      if (!isValidLockFps(static_cast<uint8_t>(v))) {
        sendError(400, "无效的帧率锁档位，支持 0 / 30 / 60。"); return;
      }
      newLock = static_cast<uint8_t>(v);
    }
    if (server.hasArg("spi_mhz")) {
      const int v = server.arg("spi_mhz").toInt();
      if (!isValidSpiMhz(static_cast<uint8_t>(v))) {
        sendError(400, "无效的 SPI 频率，支持 40 / 60 / 80 MHz。"); return;
      }
      newSpi = static_cast<uint8_t>(v);
    }

    if (newPwm != pwmKhz) {
      pwmKhz = newPwm;
      displayDriver.setBacklightPwmKhz(pwmKhz);
      if (preferencesReady) nvsPutUCharIfChanged(settings, "bl_khz", pwmKhz);
    }
    if (newSpi != spiMhz) {
      spiMhz = newSpi;
      displayDriver.setSpiMhz(spiMhz);
      if (preferencesReady) nvsPutUCharIfChanged(settings, "spi_mhz", spiMhz);
    }
    if (preferencesReady) {
      nvsPutUCharIfChanged(settings, "blk_flr", newFloor);
      nvsPutUCharIfChanged(settings, "lck_fps", newLock);
    }
    cmdQueue.push(coreCmd::CoreCommand::makeSetCamera(pwmKhz, newFloor, newLock));
    char out[140];
    snprintf(out, sizeof(out),
             "{\"ok\":true,\"pwm_khz\":%u,\"black_floor\":%u,\"lock_fps\":%u,\"spi_mhz\":%u}",
             pwmKhz, newFloor, newLock, spiMhz);
    sendCorsHeaders();
    server.send(200, "application/json", out);
  });

  // --- New P2 Wi-Fi Thermal Sleep Toggle Endpoint ---
  server.on("/api/wifi/thermal", HTTP_POST, [touchActivity]() {
    touchActivity();
    const String arg = server.arg("enabled");
    const bool en = (arg == "1" || arg == "true");
    if (preferencesReady) netServices.saveThermalSleep(settings, en);
    else netServices.wifiThermalSleep = en;
    thermalWakeCtrl.setThermalSleepEnabled(en, millis());
    sendCorsHeaders();
    server.send(200, "application/json",
                String("{\"ok\":true,\"wifi_thermal_sleep\":") + (en ? "true" : "false") + "}");
  });

  server.on("/api/eco/catalog", HTTP_GET, [touchActivity]() {
    touchActivity();
    String res = "{\"ok\":true,\"active_list\":";
    res += jsonText(ecoReefScene.activeSpecList.c_str());
    res += ",\"species\":[";
    for (int i = 0; i < ecoReef::SPECIES_COUNT; ++i) {
      if (i) res += ',';
      const auto &sp = ecoReef::SPECIES[i];
      res += "{\"id\":"; res += jsonText(sp.id);
      res += ",\"name\":"; res += jsonText(sp.name);
      res += ",\"layer\":"; res += String(static_cast<int>(sp.layer));
      res += '}';
    }
    res += "],\"presets\":[";
    for (int i = 0; i < ecoReef::PRESET_COUNT; ++i) {
      if (i) res += ',';
      res += "{\"id\":"; res += jsonText(ecoReef::PRESETS[i].id);
      res += ",\"name\":"; res += jsonText(ecoReef::PRESETS[i].name);
      res += ",\"items\":"; res += jsonText(ecoReef::PRESETS[i].items);
      res += '}';
    }
    res += "]}";
    sendCorsHeaders();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", res);
  });

  server.on("/api/eco/roster", HTTP_POST, [touchActivity]() {
    touchActivity();
    String list = server.arg("list");
    const String preset = server.arg("preset");
    if (!preset.isEmpty()) {
      for (int i = 0; i < ecoReef::PRESET_COUNT; ++i) {
        if (preset == ecoReef::PRESETS[i].id) { list = ecoReef::PRESETS[i].items; break; }
      }
    }
    if (list.isEmpty()) { sendError(400, "请选择至少一种生物。"); return; }
    if (preferencesReady) nvsPutStringIfChanged(settings, "eco_roster", list);
    if (rosterMutex && xSemaphoreTake(rosterMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
      pendingRosterCsv = list;
      xSemaphoreGive(rosterMutex);
    }
    cmdQueue.push(coreCmd::CoreCommand::makeSetRoster(""));
    String res = "{\"ok\":true,\"active_list\":";
    res += jsonText(list.c_str());
    res += '}';
    sendCorsHeaders();
    server.send(200, "application/json; charset=utf-8", res);
  });

  server.on("/api/fish/custom", HTTP_GET, [touchActivity]() {
    touchActivity();
    auto list = customFishStore.list();
    String res = "{\"ok\":true,\"items\":[";
    for (size_t i = 0; i < list.size(); ++i) {
      if (i) res += ',';
      res += "{\"id\":"; res += jsonText(list[i].id.c_str());
      res += ",\"name\":"; res += jsonText(list[i].name.c_str());
      res += ",\"layer\":"; res += String(list[i].layer);
      res += ",\"type\":"; res += list[i].isVector ? "\"vector\"" : "\"pixel\"";
      res += '}';
    }
    res += "]}";
    sendCorsHeaders();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", res);
  });

  server.on("/api/fish/custom", HTTP_POST, [touchActivity]() {
    touchActivity();
    String id = server.arg("id");
    String name = server.arg("name");
    const uint8_t layer = static_cast<uint8_t>(server.arg("layer").toInt());
    auto hexNib = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    if (id.isEmpty()) {
      char buf[16];
      snprintf(buf, sizeof(buf), "f%lu", static_cast<unsigned long>(millis() % 1000000));
      id = buf;
    }
    if (server.arg("format") == "vfish" || server.hasArg("vfish")) {
      const String vhex = server.arg("vfish");
      const size_t blen = vhex.length() / 2;
      if ((vhex.length() & 1) != 0 || blen < 28 || blen > CustomFishStore::kMaxVfishBytes) {
        sendError(400, "矢量鱼数据长度无效（需 28~512 字节 .vfish）。"); return;
      }
      uint8_t vbuf[CustomFishStore::kMaxVfishBytes];
      for (size_t i = 0; i < blen; ++i) {
        const int hi = hexNib(vhex[i * 2]), lo = hexNib(vhex[i * 2 + 1]);
        if (hi < 0 || lo < 0) { sendError(400, "矢量鱼十六进制编码无效。"); return; }
        vbuf[i] = static_cast<uint8_t>((hi << 4) | lo);
      }
      if (!customFishStore.saveVector(id, vbuf, blen)) {
        sendError(400, "矢量鱼校验失败或已达上限（最多 24 条）。"); return;
      }
      String res = "{\"ok\":true,\"id\":"; res += jsonText(id.c_str());
      res += ",\"type\":\"vector\",\"bytes\":"; res += String(blen); res += '}';
      sendCorsHeaders();
      server.send(200, "application/json; charset=utf-8", res);
      return;
    }
    const String hex = server.arg("pixels");
    if (hex.length() != CustomFishStore::kPixelCount * 4) {
      sendError(400, "像素数据格式错误（需 32x32 RGB565 或 .vfish 矢量数据）。"); return;
    }
    if (name.isEmpty()) name = "手绘小鱼";
    uint16_t pixels[CustomFishStore::kPixelCount];
    for (int i = 0; i < CustomFishStore::kPixelCount; ++i) {
      const int o = i * 4;
      const int n0 = std::max(0, hexNib(hex[o])), n1 = std::max(0, hexNib(hex[o + 1]));
      const int n2 = std::max(0, hexNib(hex[o + 2])), n3 = std::max(0, hexNib(hex[o + 3]));
      pixels[i] = static_cast<uint16_t>((n0 << 12) | (n1 << 8) | (n2 << 4) | n3);
    }
    if (!customFishStore.save(id, name, layer, pixels)) {
      sendError(500, "保存失败（最多保存 24 条手绘鱼）。"); return;
    }
    String res = "{\"ok\":true,\"id\":"; res += jsonText(id.c_str());
    res += ",\"type\":\"pixel\"}";
    sendCorsHeaders();
    server.send(200, "application/json; charset=utf-8", res);
  });

  server.on("/api/fish/custom/delete", HTTP_POST, [touchActivity]() {
    touchActivity();
    const String id = server.arg("id");
    if (id.isEmpty() || !customFishStore.remove(id)) {
      sendError(404, "未找到该手绘鱼。"); return;
    }
    sendOk();
  });

  server.on("/api/holiday/firework", HTTP_POST, [touchActivity]() {
    touchActivity();
    cmdQueue.push(coreCmd::CoreCommand::makeHolidayFirework());
    sendOk();
  });

  server.on("/api/holiday/theme", HTTP_POST, [touchActivity]() {
    touchActivity();
    const int th = server.arg("theme").toInt();
    const uint8_t t = (th >= 0 && th <= 2) ? static_cast<uint8_t>(th) : 0;
    if (preferencesReady) nvsPutUCharIfChanged(settings, "tree_theme", t);
    cmdQueue.push(coreCmd::CoreCommand::makeHolidayTheme(t));
    sendOk();
  });

  // --- Async Non-Blocking Wi-Fi Scan (Core 0) ---
  server.on("/api/wifi/scan", HTTP_GET, [touchActivity]() {
    touchActivity();
    if (server.arg("refresh") == "1") netServices.triggerAsyncScan();
    const String res = netServices.scanResultJson();
    sendCorsHeaders();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", res);
  });

  server.on("/api/wifi/save", HTTP_POST, [touchActivity]() {
    touchActivity();
    const String ssid = server.arg("ssid");
    const String pass = server.arg("pass");
    if (ssid.isEmpty()) { sendError(400, "请输入 Wi-Fi 名称。"); return; }
    if (!preferencesReady) { sendError(503, "存储不可用。"); return; }
    netServices.saveWifi(settings, ssid, pass);
    sendOk();
    netServices.scheduleReconnect(600);
  });

  server.on("/api/wifi/clear", HTTP_POST, [touchActivity]() {
    touchActivity();
    if (preferencesReady) netServices.clearWifi(settings);
    sendOk();
    netServices.scheduleReconnect(600);
  });

  server.on("/api/ornament", HTTP_POST, [touchActivity]() {
    touchActivity();
    if (server.hasArg("show_clock")) netServices.showClock = server.arg("show_clock") == "1";
    if (server.hasArg("day_night")) netServices.dayNightEnabled = server.arg("day_night") == "1";
    if (server.hasArg("weather")) netServices.weatherEnabled = server.arg("weather") == "1";
    if (server.hasArg("sleep_enabled")) netServices.sleepEnabled = server.arg("sleep_enabled") == "1";
    if (server.hasArg("sleep_start")) netServices.sleepStartHour = static_cast<uint8_t>(server.arg("sleep_start").toInt() % 24);
    if (server.hasArg("sleep_end")) netServices.sleepEndHour = static_cast<uint8_t>(server.arg("sleep_end").toInt() % 24);
    if (server.hasArg("city_name") && !server.arg("city_name").isEmpty()) netServices.cityName = server.arg("city_name");
    if (server.hasArg("city_lat")) netServices.cityLat = server.arg("city_lat").toFloat();
    if (server.hasArg("city_lon")) netServices.cityLon = server.arg("city_lon").toFloat();
    if (preferencesReady) netServices.saveOrnamentConfig(settings);
    netServices.lastWeatherSyncMs = 0;
    frameRefresh.invalidate();
    sendOk();
  });

  server.on("/api/test", HTTP_POST, [touchActivity]() { touchActivity(); startTest(8000); sendOk(); });
  server.on("/api/info", HTTP_POST, [touchActivity]() { touchActivity(); startInfo(); sendOk(); });

  server.on("/api/settings", HTTP_POST, [touchActivity]() {
    touchActivity();
    const String requestedRotation = server.arg("rotation");
    const String requestedInverted = server.arg("inverted");
    const String requestedMirror = server.arg("mirror");
    if (requestedRotation.length() != 1 || requestedRotation[0] < '0' || requestedRotation[0] > '3' ||
        (requestedInverted != "0" && requestedInverted != "1") ||
        (requestedMirror != "0" && requestedMirror != "1")) {
      sendError(400, "屏幕设置无效，请刷新页面后重试。"); return;
    }
    if (!preferencesReady) { sendError(503, "设置存储不可用，请重新上电。"); return; }
    const uint8_t newRotation = requestedRotation[0] - '0';
    const bool newInverted = requestedInverted == "1";
    const bool newMirror = requestedMirror == "1";
    const uint8_t packed = newRotation | (newInverted ? 4 : 0) | (newMirror ? 8 : 0);
    nvsPutUCharIfChanged(settings, "display", packed);
    rotation = newRotation;
    inverted = newInverted;
    mirrored = newMirror;
    displayDriver.setRotationAndMirror(rotation, mirrored);
    displayDriver.setInvert(inverted);
    frameRefresh.invalidate();
    infoWasDrawn = false;
    testWasDrawn = false;
    sendOk();
  });

  server.on("/api/brightness", HTTP_POST, [touchActivity]() {
    touchActivity();
    if (!server.hasArg("value")) { sendError(400, "缺少亮度参数 value (10~100)。"); return; }
    const int v = server.arg("value").toInt();
    backlightPct = static_cast<uint8_t>(std::max(10, std::min(100, v)));
    if (preferencesReady) nvsPutUCharIfChanged(settings, "bl_pct", backlightPct);
    applyBacklight(netServices.displaySleeping);
    sendCorsHeaders();
    server.send(200, "application/json", String("{\"ok\":true,\"brightness\":") + String(backlightPct) + "}");
  });

  server.on("/api/ota", HTTP_POST, [touchActivity]() {
    touchActivity();
    sendCorsHeaders();
    if (otaHasError || Update.hasError()) {
      const String msg = otaErrorMsg.isEmpty() ? String(Update.errorString()) : otaErrorMsg;
      server.send(400, "application/json; charset=utf-8",
                  String("{\"ok\":false,\"error\":") + jsonText(msg.c_str()) + "}");
    } else {
      server.send(200, "application/json", "{\"ok\":true,\"reboot\":true}");
      otaRebootPending = true;
      otaRebootAt = millis() + 450;
    }
  }, []() {
    HTTPUpload &upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      otaHasError = false;
      otaErrorMsg = "";
      const esp_partition_t *nextPart = esp_ota_get_next_update_partition(nullptr);
      if (!nextPart) {
        otaHasError = true;
        otaErrorMsg = "未找到可用的 OTA 备用分区，请先通过 USB 串口刷入双 OTA 分区表。";
        return;
      }
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
        otaHasError = true;
        otaErrorMsg = String("OTA 初始化失败: ") + Update.errorString();
      }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (otaHasError) return;
      if (upload.totalSize == 0 && upload.currentSize > 0 && upload.buf[0] != 0xE9) {
        otaHasError = true;
        otaErrorMsg = "固件魔数校验失败（非有效 ESP32 .bin 镜像），已中止防变砖。";
        Update.abort();
        return;
      }
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        otaHasError = true;
        otaErrorMsg = String("OTA 写入失败: ") + Update.errorString();
        Update.abort();
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (otaHasError) return;
      if (!Update.end(true)) {
        otaHasError = true;
        otaErrorMsg = String("OTA 校验失败: ") + Update.errorString();
      }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
      Update.abort();
      otaHasError = true;
      otaErrorMsg = "OTA 上传被中断。";
    }
  });

  server.onNotFound([touchActivity]() {
    touchActivity();
    if (server.method() == HTTP_OPTIONS) {
      sendCorsHeaders();
      server.sendHeader("Access-Control-Max-Age", "86400");
      server.send(204, "text/plain", "");
      return;
    }
    sendError(404, "找不到这个接口。");
  });
  server.begin();
}

// ============================================================================
// Core 0 Low-Priority Task: WebServer, Async Wi-Fi, Weather, LED, Button, Flash
// ============================================================================
static void netPeriphTask(void *) {
  uint32_t lastTickMs = millis();
  uint32_t lastTelemetryMs = lastTickMs;

  for (;;) {
    const uint32_t tStart = micros();
    const uint32_t nowMs = millis();
    const float dtSec = (nowMs >= lastTickMs) ? (nowMs - lastTickMs) * 0.001f : 0.01f;
    lastTickMs = nowMs;

    if (otaRebootPending && static_cast<int32_t>(nowMs - otaRebootAt) >= 0) {
      ESP.restart();
    }

    // 1. Handle HTTP & network only when Wi-Fi is awake
    if (wifiReady && !thermalWakeCtrl.isWifiSleeping()) {
      server.handleClient();
      netServices.update();
    }

    // 2. Thermal Wi-Fi sleep + GPIO0 short-press wake state machine
    const bool btnPressed = thermalWake::ThermalWakeController::readWakeButtonPressed();
    const auto wakeAct = thermalWakeCtrl.step(
        nowMs, btnPressed, netServices.timeSynced,
        netServices.weatherSyncDone, netServices.weatherEnabled);
    if (wakeAct.shouldDisableWifi) {
      netServices.enterWifiThermalSleep();
      Serial.println("[Thermal] NTP/weather synced & window elapsed -> Wi-Fi RF OFF to reduce heat.");
    } else if (wakeAct.shouldEnableWifi) {
      wifiReady = netServices.wakeWifiFromThermalSleep();
      if (wifiReady) server.begin();
      Serial.println("[Thermal] GPIO0 short-press wake -> Wi-Fi & Studio ON (10 min window).");
    }

    // 3. Onboard GPIO21 WS2812 ambient breathing LED
    ambientLed::AmbientState ledState{};
    ledState.dayPhase = netServices.dayPhase();
    ledState.isRaining = netServices.weatherEnabled && netServices.isRaining;
    ledState.isSnowing = netServices.weatherEnabled && netServices.isSnowing;
    ledState.displaySleeping = netServices.displaySleeping;
    ambientLedCtrl.update(nowMs, ledState);

    // 4. Throttled A/B dual-slot atomic LittleFS persistence (strictly on Core 0!)
    if (ecoSaveSched.shouldFlush(dtSec)) {
      EcoSnapshot snapToSave{};
      bool haveSnap = false;
      if (ecoSnapMutex && xSemaphoreTake(ecoSnapMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        snapToSave = latestEcoSnap;
        haveSnap = true;
        xSemaphoreGive(ecoSnapMutex);
      }
      if (haveSnap && ecoStorage.saveAtomic(snapToSave)) {
        ecoSaveSched.onFlushed();
      }
    }

    // 5. System telemetry sampling (every 2 s)
    core0BusyUsAccum += (micros() - tStart);
    if (nowMs - lastTelemetryMs >= 2000) {
      const float winUs = static_cast<float>(nowMs - lastTelemetryMs) * 1000.0f;
      cachedCore0Pct = std::min(100.0f, (core0BusyUsAccum * 100.0f) / std::max(1.0f, winUs));
      cachedCore1Pct = std::min(100.0f, (core1BusyUsAccum * 100.0f) / std::max(1.0f, winUs));
      core0BusyUsAccum = 0;
      core1BusyUsAccum = 0;
      cachedDmaLargestFree = static_cast<uint32_t>(heap_caps_get_largest_free_block(MALLOC_CAP_DMA));
      cachedChipTempC = temperatureRead();
      timing.updateSystemTelemetry(cachedDmaLargestFree, cachedCore0Pct, cachedCore1Pct,
                                   cachedChipTempC, measuredFps);
      lastTelemetryMs = nowMs;
    }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

static void startNetwork() {
  netServices.loadConfig(settings, AP_PREFIX);
  wifiReady = netServices.begin();
  if (wifiReady) {
    configureRoutes();
  } else {
    Serial.println("Wi-Fi failed. Aquarium and serial controls remain available.");
    WiFi.mode(WIFI_OFF);
  }
}

// ============================================================================
// Core 1 Real-Time Renderer (240x240 Internal SRAM -> Async DMA Strip Push)
// ============================================================================
static void renderAquarium(uint32_t frameIntervalUs) {
  uint32_t stageUs[FrameTiming::kStageCount] = {};
  stageUs[FrameTiming::kSim] = lastSimUs;
  const uint32_t drawStarted = micros();

  if (activeScene->style == SceneStyle::EcoReef) {
    int h = 0, m = 0, s = 0;
    const bool clkOk = netServices.localClock(h, m, s);
    ecoReefScene.renderNative(frame.getBuffer(), SCREEN_SIZE, netServices.dayPhase(),
                              netServices.showClock, h, m, clkOk, hostMicrosFn, stageUs);
  } else if (activeScene->style == SceneStyle::HolidayTree) {
    holidayTreeScene.renderNative(ecoReefScene.bioCanvas, frame.getBuffer(), SCREEN_SIZE, ecoReefScene.glowScale);
  } else if (activeScene->style == SceneStyle::Symbols) {
    renderSymbolScene(frame, aquarium);
  } else if (activeScene->style == SceneStyle::CompleteReef) {
    completeReef.render(frame, []() { return micros(); });
    stageUs[FrameTiming::kBg] = completeReef.backgroundUs;
    stageUs[FrameTiming::kAnimals] = completeReef.animalsUs;
  } else if (activeScene->style == SceneStyle::Dandelion) {
    renderDandelionScene(frame);
#if !defined(AQUARIUM_S3_DUAL_OTA)
  } else if (activeScene->style == SceneStyle::Botanical) {
    renderBotanicalScene(frame, activeScene->assetIndex);
  } else if (activeScene->style == SceneStyle::JellyfishChase) {
    jellyfishChaseScene.render(frame.getBuffer());
  } else if (activeScene->style == SceneStyle::Planet) {
    planetScene.render(frame, unsigned(activeScene->assetIndex));
#endif
  } else if (activeScene->style == SceneStyle::Cosmos) {
    cosmosScene.render(frame);
  } else if (activeScene->style == SceneStyle::EarthMoon) {
    earthMoonScene.render(frame);
  } else if (activeScene->style == SceneStyle::SolarSystem) {
    solarSystemScene.render(frame);
  } else {
    frame.fillScreen(0);
  }

  uint16_t *pixels = frame.getBuffer();
#if defined(AQUARIUM_S3_DUAL_OTA)
  if (activeScene->style != SceneStyle::EcoReef && activeScene->style != SceneStyle::HolidayTree) {
    fullScreenFrame::expand(pixels);
  }
#else
  if (activeScene->style != SceneStyle::JellyfishChase &&
      activeScene->style != SceneStyle::EcoReef &&
      activeScene->style != SceneStyle::HolidayTree) {
    fullScreenFrame::expand(pixels);
  }
#endif
  // Zero CPU pixel-swap mirroring: hardware MADCTL handles horizontal mirror!

  if (fbSnapRequested && fbSnapBuf) {
    std::memcpy(fbSnapBuf, pixels, static_cast<size_t>(SCREEN_SIZE) * SCREEN_SIZE * sizeof(uint16_t));
    fbSnapRequested = false;
    if (fbSnapDoneSem) xSemaphoreGive(fbSnapDoneSem);
  }

  const uint32_t dmaWaitStart = micros();
  displayDriver.submitFrame(pixels);
  const uint32_t dmaWaitEnd = micros();

  stageUs[FrameTiming::kDmaWait] = dmaWaitEnd - dmaWaitStart;
  stageUs[FrameTiming::kTotal] = (dmaWaitEnd - drawStarted) + lastSimUs;
  const uint32_t cleanIntervalUs = (frameIntervalUs > 200000u) ? stageUs[FrameTiming::kTotal] : frameIntervalUs;
  timing.recordStages(stageUs, cleanIntervalUs);
  timing.spiMs = displayDriver.getLastPushUs() * 0.001f;
}

static void readSerial() {
  for (int n = 0; n < 16 && Serial.available(); ++n) {
    const char command = Serial.read();
    if (command == 'f' || command == 'F') Serial.printf("Food added: %d\n", applyFeedOnCore1(false));
    else if (command == 't' || command == 'T') startTest(8000);
    else if (command == 'i' || command == 'I') startInfo();
    else if (command == 'r' || command == 'R') {
      rotation = (rotation + 1) % 4;
      displayDriver.setRotationAndMirror(rotation, mirrored);
      startTest(8000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(250);

  ecoSnapMutex = xSemaphoreCreateMutex();
  rosterMutex = xSemaphoreCreateMutex();
  fbSnapMutex = xSemaphoreCreateMutex();
  fbSnapDoneSem = xSemaphoreCreateBinary();
  fbSnapBuf = static_cast<uint16_t *>(
      heap_caps_malloc(static_cast<size_t>(SCREEN_SIZE) * SCREEN_SIZE * sizeof(uint16_t),
                       MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));

  preferencesReady = settings.begin("cyberfish", false);
  uint8_t savedEcoMode = 0;
  uint8_t savedBoids = 18;
  if (preferencesReady) {
    const uint8_t packed = settings.getUChar("display", 4);
    rotation = packed & 3;
    inverted = (packed & 4) != 0;
    mirrored = (packed & 8) != 0;
    const String savedScene = settings.getString("scene", "");
    activeScene = &restoreScene(savedScene.c_str(), *activeScene);
    backlightPct = std::max<uint8_t>(10, std::min<uint8_t>(100, settings.getUChar("bl_pct", 100)));
    spiMhz = sanitizeSpiMhz(settings.getUChar("spi_mhz", SPI_SPEED_DEFAULT_MHZ));
    pwmKhz = sanitizeBacklightPwmKhz(settings.getUChar("bl_khz", BL_PWM_DEFAULT_KHZ));
    blackFloor = settings.getUChar("blk_flr", 10);
    lockFps = settings.getUChar("lck_fps", LOCK_FPS_DEFAULT);
    if (!isValidLockFps(lockFps)) lockFps = 0;
    savedEcoMode = settings.getUChar("eco_mode", 0);
    savedBoids = std::min<uint8_t>(20, settings.getUChar("eco_boids", 18));
  }

  // Initialize Plan A1 DisplayDriverS3 (internal DMA 2x 240x24 ping-pong strips + hardware MADCTL)
  if (!displayDriver.begin(spiMhz, pwmKhz, rotation, mirrored, inverted)) {
    Serial.println("FATAL: DisplayDriverS3 initialization failed.");
  }
  applyBacklight(false);

  // Allocate single 240x240 RGB565 drawing surface in internal SRAM (115.2 KB)
  frameReady = frame.begin(SCREEN_SIZE * SCREEN_SIZE);
  if (!frameReady) {
    Serial.printf("FATAL: %d-byte internal SRAM framebuffer allocation failed.\n",
                  2 * SCREEN_SIZE * SCREEN_SIZE);
    return;
  }

  // Allocate large scene objects (~71 KB combined) in OPI PSRAM so internal DMA SRAM stays >60 KB free
  void *ecoMem = heap_caps_calloc(1, sizeof(ecoReef::Scene), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!ecoMem) ecoMem = calloc(1, sizeof(ecoReef::Scene));
  ecoReefScenePtr = new (ecoMem) ecoReef::Scene();

  void *treeMem = heap_caps_calloc(1, sizeof(holidayTree::Scene), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!treeMem) treeMem = calloc(1, sizeof(holidayTree::Scene));
  holidayTreeScenePtr = new (treeMem) holidayTree::Scene();

  aquarium.reset(esp_random());
  completeReef.reset(esp_random());
  customFishStore.begin();
  ecoReefScene.begin(settings, customFishStore);
  ecoReefScene.bioCanvas.setBlackFloor(blackFloor);
  ecoReefScene.setEcoMode(savedEcoMode);
  ecoReefScene.setBoidCount(savedBoids);

  // Restore A/B dual-slot atomic ecological snapshot from LittleFS
  EcoSnapshot loadedSnap{};
  if (ecoStorage.load(loadedSnap)) {
    ecoReefScene.importSnapshot(loadedSnap);
    Serial.printf("[EcoStorage] Restored seq=%lu mode=%u boids=%u algae=%.2f meals=%lu\n",
                  static_cast<unsigned long>(loadedSnap.seq),
                  static_cast<unsigned>(loadedSnap.mode),
                  static_cast<unsigned>(loadedSnap.boidCount),
                  static_cast<double>(loadedSnap.algae),
                  static_cast<unsigned long>(loadedSnap.meals));
  }
  publishEcoSnapshotToCore0();

  holidayTreeScene.begin(settings.getUChar("tree_theme", 0));
  aquarium.setLayout(activeScene->fishCount, activeScene->marginX, activeScene->minY, activeScene->maxY,
                     activeScene->speedScale, false);

  // Initialize P2 onboard GPIO21 WS2812 ambient LED & GPIO0 wake button
  ambientLedCtrl.begin();
  thermalWake::ThermalWakeController::initWakePins();

  startNetwork();
  thermalWakeCtrl.begin(millis(), netServices.wifiThermalSleep);

  // Launch Core 0 low-priority communication & peripheral task (Core 1 stays strictly real-time)
  xTaskCreatePinnedToCore(netPeriphTask, "netPeriph", 6144, nullptr, 1, nullptr, 0);

  esp_ota_mark_app_valid_cancel_rollback();
  startInfo();
  showInfo();
  infoWasDrawn = true;

  lastFrameAt = fpsWindowAt = millis();
  lastFrameUs = micros();
  Serial.printf("CyberAquarium %s v%s | SPI=%uMHz PWM=%ukHz Floor=%u | DMA_max=%lu B\n",
                BOARD_NAME, FIRMWARE_VERSION, spiMhz, pwmKhz, blackFloor,
                static_cast<unsigned long>(heap_caps_get_largest_free_block(MALLOC_CAP_DMA)));
}

void loop() {
  if (!frameReady) { delay(100); return; }

  const uint32_t loopStartUs = micros();

  // 1. Drain lock-free commands from Core 0 (zero blocking)
  drainCommandsOnCore1();
  readSerial();

  // 2. Display sleep transition
  const bool wantSleep = netServices.shouldSleepNow() && !activeUntil(infoUntil) && !activeUntil(testUntil);
  if (wantSleep != netServices.displaySleeping) {
    netServices.displaySleeping = wantSleep;
    applyBacklight(wantSleep);
    displayDriver.setDisplayEnabled(!wantSleep);
    if (!wantSleep) frameRefresh.invalidate();
  }
  if (netServices.displaySleeping) {
    delay(40);
    return;
  }

  // 3. Optional camera-mode FPS lock (0 = unlocked free-running)
  const uint32_t nowUs = micros();
  if (lockFps > 0) {
    const uint32_t targetUs = 1000000u / lockFps;
    if (nowUs - lastFrameUs < targetUs) {
      delayMicroseconds(std::min<uint32_t>(500u, targetUs - (nowUs - lastFrameUs)));
      return;
    }
  }

  const uint32_t frameIntervalUs = nowUs - lastFrameUs;
  lastFrameUs = nowUs;

  const uint32_t now = millis();
  const bool complete = activeScene->style == SceneStyle::CompleteReef;
  const uint32_t elapsed = now - lastFrameAt;
  const float dt = simulationSeconds(elapsed, complete);
  if (complete && elapsed > 1000) timing.droppedMs += elapsed - 1000;
  lastFrameAt = now;

  // 4. Step active scene physics & ecosystem
  const uint32_t simStarted = micros();
  if (activeScene->style == SceneStyle::EcoReef) {
    ecoReefScene.update(dt, netServices.weatherEnabled && netServices.isRaining);
    if (ecoReefScene.isEcoDirty()) {
      ecoSaveSched.markDirty();
      ecoReefScene.clearEcoDirty();
    }
    publishEcoSnapshotToCore0();
  } else if (activeScene->style == SceneStyle::HolidayTree) {
    holidayTreeScene.update(dt * ecoReefScene.speedScale);
  } else if (activeScene->style == SceneStyle::CompleteReef) {
    completeReef.update(dt);
  } else if (activeScene->style == SceneStyle::Symbols) {
    aquarium.update(dt);
  } else if (activeScene->style == SceneStyle::Cosmos) {
    cosmosScene.update(elapsed);
  } else if (activeScene->style == SceneStyle::EarthMoon) {
    earthMoonScene.update(elapsed);
  } else if (activeScene->style == SceneStyle::SolarSystem) {
    solarSystemScene.update(elapsed);
#if !defined(AQUARIUM_S3_DUAL_OTA)
  } else if (activeScene->style == SceneStyle::JellyfishChase) {
    jellyfishChaseScene.update(elapsed);
  } else if (activeScene->style == SceneStyle::Planet) {
    planetScene.update(elapsed);
#endif
  }
  lastSimUs = micros() - simStarted;

  // 5. Render & submit frame via Plan A1 async DMA
  if (activeUntil(testUntil)) {
    if (!testWasDrawn) { showTest(); testWasDrawn = true; }
  } else if (activeUntil(infoUntil)) {
    if (!infoWasDrawn) { showInfo(); infoWasDrawn = true; }
  } else {
    if (testWasDrawn || infoWasDrawn) {
      testWasDrawn = false;
      infoWasDrawn = false;
      frameRefresh.invalidate();
    }
    const bool wantsFrame = sceneAnimated(*activeScene);
    if (frameRefresh.needed(wantsFrame)) {
      renderAquarium(frameIntervalUs);
      frameRefresh.rendered();
      ++frameCount;
    }
  }

  core1BusyUsAccum += (micros() - loopStartUs);

  // 6. Publish rolling telemetry every 2s & log every 10s
  const uint32_t finished = millis();
  if (finished - fpsWindowAt >= 2000) {
    measuredFps = frameCount * 1000.0f / (finished - fpsWindowAt);
    frameCount = 0;
    fpsWindowAt = finished;
    timing.publish();
  }
  if (finished - lastLogAt >= 10000) {
    Serial.printf(
        "fps=%.1f p99=%.2fms jit=%.2fms bloom=%.0fus dma_free=%lu core0=%.1f%% core1=%.1f%% "
        "temp=%.1fC eco=%s boids=%u algae=%.2f floor=%u pwm=%ukHz spi=%uMHz\n",
        measuredFps, timing.p99Ms, timing.jitterP99Ms, timing.us[FrameTiming::kBloom],
        static_cast<unsigned long>(cachedDmaLargestFree),
        static_cast<double>(cachedCore0Pct), static_cast<double>(cachedCore1Pct),
        static_cast<double>(cachedChipTempC),
        ecoReefScene.getEcoMode() == 1 ? "keeper" : "observer",
        static_cast<unsigned>(ecoReefScene.getBoidCount()),
        static_cast<double>(ecoReefScene.getAlgae()),
        static_cast<unsigned>(blackFloor),
        static_cast<unsigned>(displayDriver.backlightPwmKhz()),
        static_cast<unsigned>(displayDriver.spiMhz()));
    lastLogAt = finished;
  }
}
