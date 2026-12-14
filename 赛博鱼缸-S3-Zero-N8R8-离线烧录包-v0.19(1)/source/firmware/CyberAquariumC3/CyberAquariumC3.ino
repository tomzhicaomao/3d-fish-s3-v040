// Shared aquarium for ESP32-C3 SuperMini and Waveshare ESP32-S3-Zero N8R8.
// Pin names refer to GPIO numbers, never header positions.
#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <esp_system.h>
#include <esp_ota_ops.h>
#include "Aquarium.h"
#include "SceneCatalog.h"
#include "SymbolScene.h"
#include "DandelionScene.h"
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(AQUARIUM_C3_SCENE_TEST)
#define AQUARIUM_EXTENDED_SCENES 1
#if !defined(AQUARIUM_S3_DUAL_OTA)
#include "BotanicalScene.h"
#include "PrismChaseScene.h"
#include "PlanetScene.h"
#endif
#include "CosmosScene.h"
#include "EarthMoonScene.h"
#include "SolarSystemScene.h"
#endif
#include "ReefScene.h"
#include "NetServices.h"
#include "CustomFishStore.h"
#include "EcoReefScene.h"
#include "HolidayTreeScene.h"
#include "FrameTiming.h"
#include "FrameRefresh.h"
#include "BoardProfile.h"
#if defined(AQUARIUM_EXTENDED_SCENES)
#include "InternalFrame.h"
#include "FullScreenFrame.h"
#endif
#include "ControlPageGzip.h"

constexpr int VIEW_SIZE = Aquarium::kSize;
#if defined(AQUARIUM_EXTENDED_SCENES)
static_assert(VIEW_SIZE == fullScreenFrame::kSceneSize,"S3 scene canvas must match the scaler");
#if defined(AQUARIUM_C3_SCENE_TEST)
int screenSize = fullScreenFrame::kScreenSize;
#else
constexpr int screenSize = fullScreenFrame::kScreenSize;
#endif
#else
constexpr int screenSize = VIEW_SIZE;
#endif
int viewOffset(){ return (240 - screenSize) / 2; }

Adafruit_ST7789 display(&SPI, PIN_CS, PIN_DC, PIN_RES);
#if defined(AQUARIUM_EXTENDED_SCENES)
InternalFrame frame(VIEW_SIZE,VIEW_SIZE); // Allocate explicitly in internal RAM.
#else
GFXcanvas16 frame(VIEW_SIZE, VIEW_SIZE);  // 93,312 bytes, no PSRAM required.
#endif
Aquarium aquarium;
reef::Scene completeReef;
NetServices netServices;
CustomFishStore customFishStore;
ecoReef::Scene ecoReefScene;
holidayTree::Scene holidayTreeScene;
#if defined(AQUARIUM_EXTENDED_SCENES)
cosmos::Scene cosmosScene;
earthmoon::Scene earthMoonScene;
solar::Scene solarSystemScene;
#if !defined(AQUARIUM_S3_DUAL_OTA)
prismChase::Scene jellyfishChaseScene;
planets::Scene planetScene;
#endif
#endif
const SceneInfo *activeScene = findScene(BOOT_SCENE_ID);
Preferences settings;
WebServer server(80);
bool preferencesReady = false;
bool frameReady = false;
FrameRefresh frameRefresh;
bool wifiReady = false;
bool inverted = true;
bool mirrored = false;
uint8_t rotation = 0;
uint8_t backlightPct = 100;
bool otaHasError = false;
String otaErrorMsg;
bool otaRebootPending = false;
uint32_t otaRebootAt = 0;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
uint16_t *spiTxBuf = nullptr;
SemaphoreHandle_t semTxReady = nullptr;
SemaphoreHandle_t semTxDone = nullptr;
volatile uint32_t lastAsyncSpiUs = 0;

void spiFlushTask(void *) {
  for (;;) {
    if (xSemaphoreTake(semTxReady, portMAX_DELAY) == pdTRUE) {
      const uint32_t t0 = micros();
      display.startWrite();
      display.setAddrWindow(viewOffset(), viewOffset(), screenSize, screenSize);
      display.writePixels(spiTxBuf, static_cast<uint32_t>(screenSize) * screenSize, true, false);
      display.endWrite();
      lastAsyncSpiUs = micros() - t0;
      xSemaphoreGive(semTxDone);
    }
  }
}

void lockDisplayBus() {
  if (semTxDone) xSemaphoreTake(semTxDone, portMAX_DELAY);
}
void unlockDisplayBus() {
  if (semTxDone) xSemaphoreGive(semTxDone);
}
#else
void lockDisplayBus() {}
void unlockDisplayBus() {}
#endif
char apName[28] = {};
String apPassword;
uint32_t infoUntil = 0;
uint32_t testUntil = 0;
uint32_t lastFeed = 0;
bool hasFed = false;
uint32_t lastFrameAt = 0;
uint32_t fpsWindowAt = 0;
uint32_t frameCount = 0;
uint32_t lastLogAt = 0;
float measuredFps = 0;
FrameTiming timing;
uint32_t lastSimUs=0;
bool testWasDrawn = false;
bool infoWasDrawn = false;

bool activeUntil(uint32_t deadline) {
  return deadline != 0 && static_cast<int32_t>(deadline - millis()) > 0;
}

void applyBacklight(bool sleeping) {
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(AQUARIUM_C3_SCENE_TEST)
  const uint8_t duty = sleeping ? 0 : static_cast<uint8_t>((static_cast<uint16_t>(backlightPct) * 255u) / 100u);
  ledcWrite(PIN_BL, duty);
#else
  (void)sleeping;
#endif
}

void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Accept");
}

void sendError(int code, const char *message) {
  sendCorsHeaders();
  String json = "{\"ok\":false,\"error\":\"";
  json += message;
  json += "\"}";
  server.send(code, "application/json; charset=utf-8", json);
}

void sendOk() {
  sendCorsHeaders();
  server.send(200, "application/json", "{\"ok\":true}");
}

String jsonText(const char *value) {
  String result = "\"";
  for (const unsigned char *p=reinterpret_cast<const unsigned char *>(value); *p; ++p) {
    if (*p=='"' || *p=='\\') { result+='\\'; result+=static_cast<char>(*p); }
    else if (*p<32) { char escaped[7]; snprintf(escaped,sizeof(escaped),"\\u%04x",*p); result+=escaped; }
    else result+=static_cast<char>(*p);
  }
  result+='"';
  return result;
}

void showInfo() {
  lockDisplayBus();
  // Credentials are shown directly on the LCD, not in a mirrored framebuffer.
  display.fillScreen(ST77XX_BLACK);
  display.setTextWrap(false);
  display.setTextSize(1);
  display.setTextColor(ST77XX_CYAN);
  if (netServices.staConnected) {
    display.setCursor(16, 26); display.print("Home Wi-Fi");
    display.setCursor(16, 86); display.print("Local URL");
    display.setCursor(16, 146); display.print("IP Address");
    display.setTextSize(2);
    display.setTextColor(ST77XX_WHITE);
    display.setCursor(16, 44); display.print(netServices.staSsid);
    display.setCursor(16, 104); display.print("cyberfish.local");
    display.setCursor(16, 164); display.print(netServices.currentIp());
  } else {
    display.setCursor(16, 30); display.print("Wi-Fi Hotspot");
    display.setCursor(16, 96); display.print("Password");
    display.setCursor(16, 162); display.print("IP");
    display.setTextSize(2);
    display.setTextColor(ST77XX_WHITE);
    display.setCursor(16, 48); display.print(wifiReady ? netServices.apName.c_str() : "Unavailable");
    display.setCursor(16, 114); display.print(wifiReady ? netServices.apPass.c_str() : "--");
    display.setCursor(16, 180); display.print(wifiReady ? netServices.currentIp() : String("--"));
  }
  unlockDisplayBus();
}

void showTest() {
  lockDisplayBus();
  display.fillScreen(ST77XX_BLACK);
  display.fillRect(0, 0, 80, 75, ST77XX_RED);
  display.fillRect(80, 0, 80, 75, ST77XX_GREEN);
  display.fillRect(160, 0, 80, 75, ST77XX_BLUE);
  display.drawRect(0, 0, 240, 240, ST77XX_WHITE);
  display.drawRect(viewOffset(), viewOffset(), screenSize, screenSize, ST77XX_CYAN);
  display.setTextColor(ST77XX_WHITE);
  display.setTextWrap(false);
  display.setTextSize(2);
  display.setCursor(23, 95); display.print(DISPLAY_LABEL);
  display.setTextSize(1);
  display.setCursor(23, 128); display.print("Top: RED  GREEN  BLUE");
  display.setCursor(23, 151); display.print(WIRING_LABEL);
  display.setCursor(23, 176); display.printf("Cyan box = %dx%d viewport", screenSize, screenSize);
  display.setCursor(23, 198); display.print("Serial t: repeat / r: rotate");
  unlockDisplayBus();
}

void startTest(uint32_t duration) {
  frameRefresh.invalidate();
  testUntil = millis() + duration;
  testWasDrawn = false;
  infoUntil = 0;
  infoWasDrawn = false;
}

void startInfo() {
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
    Serial.print("Wi-Fi password: "); Serial.println(netServices.apPass);
    Serial.println("Open http://192.168.4.1 while connected to this Wi-Fi.");
  }
}

int addFood(bool sinking = false) {
  if (!activeScene->feedEnabled) return -2;
  const uint32_t now = millis();
  if (hasFed && now - lastFeed < 800) return -1;
  int count = 0;
  if (activeScene->style == SceneStyle::EcoReef) {
    count = ecoReefScene.feed(sinking);
  } else {
    count = aquarium.feed();
  }
  if (count) { hasFed = true; lastFeed = now; }
  return count;
}

void configureRoutes() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Vary", "Accept-Encoding");
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char *>(CONTROL_PAGE_GZIP), sizeof(CONTROL_PAGE_GZIP));
  });
  server.on("/api/status", HTTP_GET, []() {
    char response[1400];
    const String sceneId=jsonText(activeScene->id), sceneName=jsonText(activeScene->name);
    const String staSsidJson=jsonText(netServices.staSsid.c_str());
    const String ipJson=jsonText(netServices.currentIp().c_str());
    const String cityJson=jsonText(netServices.cityName.c_str());
    const bool isEco = activeScene->style == SceneStyle::EcoReef;
    const int fishCnt = isEco ? ecoReefScene.activeCount() : activeScene->fishCount;
    const int foodCnt = isEco ? ecoReefScene.activeFoodCount() : aquarium.activeFood();
    const unsigned long mealCnt = isEco ? ecoReefScene.meals : aquarium.meals;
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
      backlightPct, jsonText(ecoReefScene.activeDecorId()).c_str(),
      ecoReefScene.glowScale, ecoReefScene.speedScale,
      FIRMWARE_VERSION,timing.simMs,timing.drawMs,timing.spiMs,
      timing.backgroundMs,timing.animalsMs,static_cast<unsigned long>(timing.droppedMs),
      BOARD_NAME,static_cast<unsigned long>(getCpuFrequencyMhz()),
      static_cast<unsigned long>(ESP.getFlashChipSize()),static_cast<unsigned long>(ESP.getPsramSize()));
    sendCorsHeaders();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", response);
  });
  server.on("/api/scenes", HTTP_GET, []() {
    String response;
    response.reserve(SCENE_COUNT*320+128);
    response = "{\"ok\":true,\"active_scene_id\":";
    response += jsonText(activeScene->id);
    response += ",\"scenes\":[";
    for (size_t i=0; i<SCENE_COUNT; ++i) {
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
  server.on("/api/scene", HTTP_POST, []() {
    if (!server.hasArg("scene_id") || server.arg("scene_id").isEmpty()) {
      sendError(400, "请选择要切换的场景。"); return;
    }
    const SceneInfo *selected = findScene(server.arg("scene_id").c_str());
    if (!selected) { sendError(404, "场景不存在，请刷新场景列表。"); return; }
    if (!preferencesReady) { sendError(503, "设置存储不可用，暂时无法切换场景。"); return; }
    if (selected==activeScene) {
      sendCorsHeaders();
      server.send(200, "application/json", String("{\"ok\":true,\"scene_id\":")+jsonText(selected->id)+"}");
      return;
    }
    const String previous = settings.getString("scene", "");
    if (previous != selected->id && settings.putString("scene", selected->id) != strlen(selected->id)) {
      sendError(500, "场景保存失败，请重试。"); return;
    }
    activeScene=selected;
    frameRefresh.invalidate();
    timing=FrameTiming{};measuredFps=0;frameCount=0;fpsWindowAt=millis();lastFrameAt=millis();
    aquarium.setLayout(selected->fishCount, selected->marginX, selected->minY, selected->maxY,
                       selected->speedScale, false);
    // Switching changes the style/layout, not food or feeding history.
    testUntil=0; infoUntil=0;
    testWasDrawn=true;
    sendCorsHeaders();
    server.send(200, "application/json", String("{\"ok\":true,\"scene_id\":")+jsonText(selected->id)+"}");
  });
  server.on("/api/feed", HTTP_POST, []() {
    if (!frameReady) { sendError(503, "画面缓存不足，请查看串口日志。"); return; }
    const bool sinking = server.arg("type") == "sinking";
    const int count = addFood(sinking);
    if (count == -2) { sendError(409, "当前场景不支持投喂，请切换到生态图鉴鱼缸或符号鱼缸。"); return; }
    if (count < 0) { sendError(429, "请间隔一秒再投喂。"); return; }
    if (!count) { sendError(409, "食物已满，等小鱼吃完再投喂。"); return; }
    sendOk();
  });
  server.on("/api/eco/fountain", HTTP_POST, []() {
    ecoReefScene.triggerFountain();
    sendOk();
  });
  server.on("/api/eco/decor", HTTP_POST, []() {
    const String decor = server.arg("decor_id");
    if (decor.isEmpty()) { sendError(400, "缺少造景主题 decor_id。"); return; }
    ecoReefScene.setDecor(decor, preferencesReady ? &settings : nullptr);
    frameRefresh.invalidate();
    sendCorsHeaders();
    server.send(200, "application/json", String("{\"ok\":true,\"decor_id\":") + jsonText(ecoReefScene.activeDecorId()) + "}");
  });
  server.on("/api/eco/tune", HTTP_POST, []() {
    const float g = server.hasArg("glow") ? server.arg("glow").toFloat() : -1.0f;
    const float s = server.hasArg("speed") ? server.arg("speed").toFloat() : -1.0f;
    ecoReefScene.setTune(g, s, preferencesReady ? &settings : nullptr);
    frameRefresh.invalidate();
    char out[96];
    snprintf(out, sizeof(out), "{\"ok\":true,\"glow\":%.2f,\"speed\":%.2f}", ecoReefScene.glowScale, ecoReefScene.speedScale);
    sendCorsHeaders();
    server.send(200, "application/json", out);
  });
  server.on("/api/eco/catalog", HTTP_GET, []() {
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
  server.on("/api/eco/roster", HTTP_POST, []() {
    String list = server.arg("list");
    const String preset = server.arg("preset");
    if (!preset.isEmpty()) {
      for (int i = 0; i < ecoReef::PRESET_COUNT; ++i) {
        if (preset == ecoReef::PRESETS[i].id) { list = ecoReef::PRESETS[i].items; break; }
      }
    }
    if (list.isEmpty()) { sendError(400, "请选择至少一种生物。"); return; }
    ecoReefScene.applyRoster(list, customFishStore, preferencesReady ? &settings : nullptr);
    frameRefresh.invalidate();
    String res = "{\"ok\":true,\"active_list\":";
    res += jsonText(ecoReefScene.activeSpecList.c_str());
    res += '}';
    sendCorsHeaders();
    server.send(200, "application/json; charset=utf-8", res);
  });
  server.on("/api/fish/custom", HTTP_GET, []() {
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
  server.on("/api/fish/custom", HTTP_POST, []() {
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
  server.on("/api/fish/custom/delete", HTTP_POST, []() {
    const String id = server.arg("id");
    if (id.isEmpty() || !customFishStore.remove(id)) {
      sendError(404, "未找到该手绘鱼。"); return;
    }
    sendOk();
  });
  server.on("/api/holiday/firework", HTTP_POST, []() {
    holidayTreeScene.launchFirework(true);
    sendOk();
  });
  server.on("/api/holiday/theme", HTTP_POST, []() {
    const int th = server.arg("theme").toInt();
    holidayTreeScene.theme = (th >= 0 && th <= 2) ? static_cast<uint8_t>(th) : 0;
    if (preferencesReady) settings.putUChar("tree_theme", holidayTreeScene.theme);
    sendOk();
  });
  server.on("/api/wifi/scan", HTTP_GET, []() {
    const int n = WiFi.scanNetworks();
    String res = "{\"ok\":true,\"networks\":[";
    bool first = true;
    for (int i = 0; i < n && i < 16; ++i) {
      String s = WiFi.SSID(i);
      if (s.isEmpty()) continue;
      if (!first) res += ',';
      first = false;
      res += "{\"ssid\":"; res += jsonText(s.c_str());
      res += ",\"rssi\":"; res += String(WiFi.RSSI(i));
      res += '}';
    }
    WiFi.scanDelete();
    res += "]}";
    sendCorsHeaders();
    server.send(200, "application/json; charset=utf-8", res);
  });
  server.on("/api/wifi/save", HTTP_POST, []() {
    const String ssid = server.arg("ssid");
    const String pass = server.arg("pass");
    if (ssid.isEmpty()) { sendError(400, "请输入 Wi-Fi 名称。"); return; }
    if (!preferencesReady) { sendError(503, "存储不可用。"); return; }
    netServices.saveWifi(settings, ssid, pass);
    sendOk();
    netServices.scheduleReconnect(600);
  });
  server.on("/api/wifi/clear", HTTP_POST, []() {
    if (preferencesReady) netServices.clearWifi(settings);
    sendOk();
    netServices.scheduleReconnect(600);
  });
  server.on("/api/ornament", HTTP_POST, []() {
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
  server.on("/api/test", HTTP_POST, []() { startTest(8000); sendOk(); });
  server.on("/api/info", HTTP_POST, []() { startInfo(); sendOk(); });
  server.on("/api/settings", HTTP_POST, []() {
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
    // Store all three fields together. Compare persisted data, because serial r
    // can temporarily change the live rotation without saving it.
    const uint8_t packed = newRotation | (newInverted ? 4 : 0) | (newMirror ? 8 : 0);
    if (settings.getUChar("display", 4) != packed && settings.putUChar("display", packed) != 1) {
      sendError(500, "屏幕设置保存失败。"); return;
    }
    rotation = newRotation; inverted = newInverted; mirrored = newMirror;
    display.setRotation(rotation);
    display.invertDisplay(inverted);
    display.fillScreen(ST77XX_BLACK);
    frameRefresh.invalidate();
    infoWasDrawn = false; testWasDrawn = false;
    sendOk();
  });
  server.on("/api/brightness", HTTP_POST, []() {
    if (!server.hasArg("value")) { sendError(400, "缺少亮度参数 value (10~100)。"); return; }
    const int v = server.arg("value").toInt();
    backlightPct = static_cast<uint8_t>(std::max(10, std::min(100, v)));
    if (preferencesReady) settings.putUChar("bl_pct", backlightPct);
    applyBacklight(netServices.displaySleeping);
    sendCorsHeaders();
    server.send(200, "application/json", String("{\"ok\":true,\"brightness\":") + String(backlightPct) + "}");
  });
  server.on("/api/ota", HTTP_POST, []() {
    sendCorsHeaders();
    if (otaHasError || Update.hasError()) {
      const String msg = otaErrorMsg.isEmpty() ? String(Update.errorString()) : otaErrorMsg;
      server.send(400, "application/json; charset=utf-8", String("{\"ok\":false,\"error\":") + jsonText(msg.c_str()) + "}");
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
  server.onNotFound([]() {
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

void startNetwork() {
  netServices.loadConfig(settings, AP_PREFIX);
  wifiReady = netServices.begin();
  if (wifiReady) configureRoutes();
  else { Serial.println("Wi-Fi failed. Aquarium and serial controls remain available."); WiFi.mode(WIFI_OFF); }
}

void renderAquarium() {
  const uint32_t drawStarted=micros();
  if (activeScene->style == SceneStyle::EcoReef) {
    int h = 0, m = 0, s = 0;
    const bool clkOk = netServices.localClock(h, m, s);
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    ecoReefScene.renderNative(frame.getBuffer(), screenSize, netServices.dayPhase(), netServices.showClock, h, m, clkOk);
#else
    ecoReefScene.render(frame, netServices.dayPhase(), netServices.showClock, h, m, clkOk);
#endif
  } else if (activeScene->style == SceneStyle::HolidayTree) {
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    holidayTreeScene.renderNative(ecoReefScene.bioCanvas, frame.getBuffer(), screenSize, ecoReefScene.glowScale);
#else
    holidayTreeScene.render(frame);
#endif
  } else if (activeScene->style == SceneStyle::Symbols) {
    renderSymbolScene(frame, aquarium);
  } else if (activeScene->style == SceneStyle::CompleteReef) {
    completeReef.render(frame,[](){return micros();});
  } else if (activeScene->style == SceneStyle::Dandelion) {
    renderDandelionScene(frame);
#if defined(AQUARIUM_EXTENDED_SCENES)
#if !defined(AQUARIUM_S3_DUAL_OTA)
  } else if (activeScene->style == SceneStyle::Botanical) {
    renderBotanicalScene(frame,activeScene->assetIndex);
  } else if (activeScene->style == SceneStyle::JellyfishChase) {
    jellyfishChaseScene.render(frame.getBuffer());
  } else if (activeScene->style == SceneStyle::Planet) {
    planetScene.render(frame,unsigned(activeScene->assetIndex));
#endif
  } else if (activeScene->style == SceneStyle::Cosmos) {
    cosmosScene.render(frame);
  } else if (activeScene->style == SceneStyle::EarthMoon) {
    earthMoonScene.render(frame);
  } else if (activeScene->style == SceneStyle::SolarSystem) {
    solarSystemScene.render(frame);
#endif
  } else {
    frame.fillScreen(0);
  }
  uint16_t *pixels = frame.getBuffer();
#if defined(AQUARIUM_C3_SCENE_TEST)
  if(activeScene->style==SceneStyle::JellyfishChase){
    if(screenSize==VIEW_SIZE)fullScreenFrame::expand<prismChase::kRenderSize,VIEW_SIZE>(pixels);
    else fullScreenFrame::expand<prismChase::kRenderSize>(pixels);
  } else if(screenSize!=VIEW_SIZE)fullScreenFrame::expand(pixels);
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
#if defined(AQUARIUM_S3_DUAL_OTA)
  if(activeScene->style!=SceneStyle::EcoReef&&activeScene->style!=SceneStyle::HolidayTree)fullScreenFrame::expand(pixels);
#else
  if(activeScene->style!=SceneStyle::JellyfishChase&&activeScene->style!=SceneStyle::EcoReef&&activeScene->style!=SceneStyle::HolidayTree)fullScreenFrame::expand(pixels);
#endif
#endif
  if (mirrored) {
    for (int y=0; y<screenSize; ++y)
      for (int x=0; x<screenSize/2; ++x)
        std::swap(pixels[y*screenSize+x], pixels[y*screenSize+screenSize-1-x]);
  }
  const uint32_t transferStarted=micros();
  uint32_t spiUs = 0;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  if (spiTxBuf && semTxReady && semTxDone) {
    xSemaphoreTake(semTxDone, portMAX_DELAY);
    std::memcpy(spiTxBuf, pixels, static_cast<size_t>(screenSize) * screenSize * sizeof(uint16_t));
    xSemaphoreGive(semTxReady);
    spiUs = lastAsyncSpiUs ? lastAsyncSpiUs : (micros() - transferStarted);
  } else {
    display.startWrite();
    display.setAddrWindow(viewOffset(), viewOffset(), screenSize, screenSize);
    display.writePixels(pixels, static_cast<uint32_t>(screenSize) * screenSize, true, false);
    display.endWrite();
    spiUs = micros() - transferStarted;
  }
#else
  display.startWrite();
  display.setAddrWindow(viewOffset(), viewOffset(), screenSize, screenSize);
  display.writePixels(pixels, static_cast<uint32_t>(screenSize) * screenSize, true, false);
  display.endWrite();
  spiUs = micros() - transferStarted;
#endif
  const bool complete=activeScene->style==SceneStyle::CompleteReef;
  timing.record(lastSimUs,transferStarted-drawStarted,spiUs,
                complete?completeReef.backgroundUs:0,complete?completeReef.animalsUs:0);
}

void readSerial() {
  // Bound work per iteration so pasted input cannot starve the animation.
  for (int n=0; n<16 && Serial.available(); ++n) {
    const char command = Serial.read();
    if (command == 'f' || command == 'F') Serial.printf("Food added: %d\n", addFood());
    else if (command == 't' || command == 'T') startTest(8000);
    else if (command == 'i' || command == 'I') startInfo();
    else if (command == 'r' || command == 'R') {
      rotation = (rotation+1)%4;
      display.setRotation(rotation);
      startTest(8000);  // Temporary rotation; save via the webpage if desired.
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(250);  // Never wait indefinitely for a computer/serial monitor.
  preferencesReady = settings.begin("cyberfish", false);
  if (preferencesReady) {
    const uint8_t packed = settings.getUChar("display",4);
    rotation = packed & 3;
    inverted = (packed & 4) != 0;
    mirrored = (packed & 8) != 0;
    const String savedScene = settings.getString("scene", "");
    activeScene=&restoreScene(savedScene.c_str(), *activeScene);
    backlightPct = std::max<uint8_t>(10, std::min<uint8_t>(100, settings.getUChar("bl_pct", 100)));
  }
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(AQUARIUM_C3_SCENE_TEST)
  ledcAttach(PIN_BL, 5000, 8);
  ledcWrite(PIN_BL, 0);
#endif
  SPI.begin(PIN_SCK, -1, PIN_MOSI, PIN_CS);
  display.init(240,240);
  display.setSPISpeed(SPI_SPEED_HZ);
  display.setRotation(rotation);
  display.invertDisplay(inverted);
  display.fillScreen(ST77XX_BLACK);
  applyBacklight(false);
#if defined(AQUARIUM_EXTENDED_SCENES)
  frameReady=frame.begin(screenSize*screenSize);
#if defined(AQUARIUM_C3_SCENE_TEST)
  if(!frameReady){
    screenSize=VIEW_SIZE;
    frameReady=frame.begin(screenSize*screenSize);
  }
#endif
#else
  frameReady = frame.getBuffer() != nullptr;
#endif
  if (!frameReady) {
    display.setTextColor(ST77XX_RED); display.setTextSize(2);
    display.setCursor(14,50); display.print("NO FRAME BUFFER");
    Serial.printf("FATAL: %d-byte framebuffer allocation failed.\n",2*screenSize*screenSize);
    return;
  }
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  if (psramFound()) {
    spiTxBuf = static_cast<uint16_t *>(heap_caps_malloc(static_cast<size_t>(screenSize) * screenSize * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (spiTxBuf) {
      semTxReady = xSemaphoreCreateBinary();
      semTxDone = xSemaphoreCreateBinary();
      xSemaphoreGive(semTxDone);
      xTaskCreatePinnedToCore(spiFlushTask, "spiFlush", 3072, nullptr, 2, nullptr, 0);
    }
  }
#endif
  aquarium.reset(esp_random());
  completeReef.reset(esp_random());
  customFishStore.begin();
  ecoReefScene.begin(settings, customFishStore);
  holidayTreeScene.begin(settings.getUChar("tree_theme", 0));
  aquarium.setLayout(activeScene->fishCount, activeScene->marginX, activeScene->minY, activeScene->maxY,
                     activeScene->speedScale, false);
  Serial.printf("CyberAquarium %s v%s / %s\n",BOARD_NAME,FIRMWARE_VERSION,WIRING_LABEL);
#if defined(AQUARIUM_C3_SCENE_TEST)
  Serial.printf("LCD viewport: %d x %d; %u scenes\n",screenSize,screenSize,unsigned(SCENE_COUNT));
#endif
  Serial.printf("CPU=%lu MHz Flash=%lu PSRAM=%lu bytes; framebuffer in internal RAM\n",
                static_cast<unsigned long>(getCpuFrequencyMhz()),static_cast<unsigned long>(ESP.getFlashChipSize()),
                static_cast<unsigned long>(ESP.getPsramSize()));
  if(IS_S3&&!psramFound())Serial.println("PSRAM unavailable: verify N8R8 board and OPI PSRAM setting. Aquarium uses internal RAM.");
  startNetwork();
  esp_ota_mark_app_valid_cancel_rollback();
  startInfo();
  // Show only connection details at boot; the test chart remains manually available.
  showInfo();
  infoWasDrawn = true;
  lastFrameAt = fpsWindowAt = millis();
  Serial.printf("Ready; free heap: %lu bytes. f=feed t=test i=info r=rotate\n",
                static_cast<unsigned long>(ESP.getFreeHeap()));
}

void loop() {
  if (otaRebootPending && static_cast<int32_t>(millis() - otaRebootAt) >= 0) {
    ESP.restart();
  }
  if (!frameReady) { delay(100); return; }
  if (wifiReady) server.handleClient();
  netServices.update();
  readSerial();
  const bool wantSleep = netServices.shouldSleepNow() && !activeUntil(infoUntil) && !activeUntil(testUntil);
  if (wantSleep != netServices.displaySleeping) {
    netServices.displaySleeping = wantSleep;
    applyBacklight(wantSleep);
    // Keep software display blanking fallback for hardware where BL is still wired to 3V3
    lockDisplayBus();
    display.enableDisplay(!wantSleep);
    if (wantSleep) display.fillScreen(ST77XX_BLACK);
    unlockDisplayBus();
    if (!wantSleep) frameRefresh.invalidate();
  }
  if (netServices.displaySleeping) { delay(40); return; }
  const uint32_t now = millis();
  if (now-lastFrameAt < FRAME_INTERVAL_MS) { delay(1); return; }
  const bool complete=activeScene->style==SceneStyle::CompleteReef;
  const uint32_t elapsed=now-lastFrameAt;
  const float dt=simulationSeconds(elapsed,complete);
  if(complete&&elapsed>1000)timing.droppedMs+=elapsed-1000;
  lastFrameAt = now;
  const uint32_t simStarted=micros();
  if (activeScene->style == SceneStyle::EcoReef) ecoReefScene.update(dt, netServices.weatherEnabled && netServices.isRaining);
  else if (activeScene->style == SceneStyle::HolidayTree) holidayTreeScene.update(dt * ecoReefScene.speedScale);
  else if (activeScene->style == SceneStyle::CompleteReef) completeReef.update(dt);
  else if (activeScene->style == SceneStyle::Symbols) aquarium.update(dt);
#if defined(AQUARIUM_EXTENDED_SCENES)
  else if (activeScene->style == SceneStyle::Cosmos) cosmosScene.update(elapsed);
  else if (activeScene->style == SceneStyle::EarthMoon) earthMoonScene.update(elapsed);
  else if (activeScene->style == SceneStyle::SolarSystem) solarSystemScene.update(elapsed);
#if !defined(AQUARIUM_S3_DUAL_OTA)
  else if (activeScene->style == SceneStyle::JellyfishChase) jellyfishChaseScene.update(elapsed);
  else if (activeScene->style == SceneStyle::Planet) planetScene.update(elapsed);
#endif
#endif
  lastSimUs=micros()-simStarted;
  if (activeUntil(testUntil)) {
    if (!testWasDrawn) { showTest(); testWasDrawn=true; }
  } else if (activeUntil(infoUntil)) {
    if (!infoWasDrawn) { showInfo(); infoWasDrawn=true; }
  } else {
    if (testWasDrawn || infoWasDrawn) {
      display.fillScreen(ST77XX_BLACK); testWasDrawn=false; infoWasDrawn=false;
      frameRefresh.invalidate();
    }
    bool wantsFrame=sceneAnimated(*activeScene);
#if defined(AQUARIUM_C3_SCENE_TEST)
    if(activeScene->style==SceneStyle::JellyfishChase)wantsFrame=jellyfishChaseScene.hasNewFrame();
#endif
    if(frameRefresh.needed(wantsFrame)){
      renderAquarium();
      frameRefresh.rendered();
      ++frameCount;
    }
  }
  const uint32_t finished=millis();
  if (finished-fpsWindowAt >= 2000) {
    measuredFps = frameCount*1000.0f/(finished-fpsWindowAt);
    frameCount=0; fpsWindowAt=finished;timing.publish();
  }
  if (finished-lastLogAt >= 10000) {
    Serial.printf("fps=%.1f sim_ms=%.2f draw_ms=%.2f spi_ms=%.2f bg_ms=%.2f animals_ms=%.2f dropped_ms=%lu heap=%lu food=%d meals=%lu\n", measuredFps,
      timing.simMs,timing.drawMs,timing.spiMs,timing.backgroundMs,timing.animalsMs,static_cast<unsigned long>(timing.droppedMs),
      static_cast<unsigned long>(ESP.getFreeHeap()),aquarium.activeFood(),
      static_cast<unsigned long>(aquarium.meals));
    lastLogAt=finished;
  }
}
