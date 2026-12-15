#pragma once
#if !defined(AQUARIUM_HOST_SIM)
#include <Adafruit_GFX.h>
#include <Preferences.h>
#include "CustomFishStore.h"
#else
#include <string>
#endif
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "Aquarium.h"
#include "EcoBioRenderer.h"
#include "EcoBoids.h"
#include "EcoSpeciesArt.h"
#include "EcoState.h"
#include "FastReefMath.h"

namespace ecoReef {

enum class Layer : uint8_t { MidFish = 0, TopJelly = 1, BottomBenthic = 2 };
enum class BodyShape : uint8_t {
  Clown = 0, Angel = 1, Tang = 2, Betta = 3, Tetra = 4, Goldfish = 5, Lion = 6, Puffer = 7,
  ClassicRay = 8, MantaRay = 9, WhaleShark = 10, Arowana = 11, SeaTurtle = 12,
  NeonShark = 13, Barracuda = 14, MorayEel = 15, Seahorse = 16,
  Jelly = 17, SakuraShrimp = 18, CrystalShrimp = 19, Crab = 20, Hermit = 21
};

struct SpeciesSpec {
  const char *id;
  const char *name;
  Layer layer;
  BodyShape shape;
  uint16_t primary;
  uint16_t secondary;
  uint16_t accent;
  uint8_t baseSize;
  float speed;
};

// 100% aligned with Studio 2.0 25-species catalog
static constexpr SpeciesSpec SPECIES[] = {
  {"clownfish",      "霓虹小丑鱼", Layer::MidFish,       BodyShape::Clown,    0xFB64, 0xFFFF, 0xFDA9, 10, 1.05f},
  {"angelfish",      "极光神仙鱼", Layer::MidFish,       BodyShape::Angel,    0x263F, 0xFF0C, 0xFFFF, 11, 0.90f},
  {"blue_tang",      "深海蓝吊",   Layer::MidFish,       BodyShape::Tang,     0x1BDF, 0xFF29, 0x079F, 10, 1.15f},
  {"yellow_tang",    "鎏金吊鱼",   Layer::MidFish,       BodyShape::Tang,     0xFEA5, 0xFFB8, 0xFCA5, 10, 1.08f},
  {"betta_neon",     "霓虹斗鱼",   Layer::MidFish,       BodyShape::Betta,    0xFA7B, 0x7B5F, 0x579F, 11, 0.86f},
  {"neon_tetra",     "冰蓝红绿灯", Layer::MidFish,       BodyShape::Tetra,    0x2F3F, 0xF9CB, 0xFA8D, 7,  1.30f},
  {"goldfish_veil",  "蝶尾金鱼",   Layer::MidFish,       BodyShape::Goldfish, 0xFBE4, 0xFECD, 0xFFBA, 10, 0.92f},
  {"lionfish",       "火焰狮子鱼", Layer::MidFish,       BodyShape::Lion,     0xFA49, 0xFF9A, 0xFCE7, 11, 0.80f},
  {"puffer",         "泡泡河豚",   Layer::MidFish,       BodyShape::Puffer,   0xFE4A, 0xFFBA, 0xFC48, 9,  0.80f},
  {"classic_ray",    "原版魔鬼鱼", Layer::MidFish,       BodyShape::ClassicRay,    0x7FBF, 0x2F1F, 0xFFFF, 14, 0.88f},
  {"manta_ray",      "幽蓝蝠鲼",   Layer::MidFish,       BodyShape::MantaRay,      0x36DF, 0x747F, 0xDFDF, 15, 0.82f},
  {"whale_shark",    "星尘鲸鲨",   Layer::MidFish,       BodyShape::WhaleShark,    0x2D3F, 0x6F9F, 0xFFFF, 16, 0.72f},
  {"arowana",        "鎏金龙鱼",   Layer::MidFish,       BodyShape::Arowana,       0xFDE5, 0xFAE7, 0xFFBA, 14, 0.96f},
  {"sea_turtle",     "极光海龟",   Layer::MidFish,       BodyShape::SeaTurtle,     0x2796, 0x5F9F, 0xDFFE, 13, 0.78f},
  {"neon_shark",     "深海荧光鲨", Layer::MidFish,       BodyShape::NeonShark,     0x45DF, 0xA75F, 0xFACF, 15, 1.18f},
  {"barracuda",      "银电梭鱼",   Layer::MidFish,       BodyShape::Barracuda,     0xC7BF, 0x46BF, 0xFF0B, 14, 1.24f},
  {"moray_eel",      "幽光海鳗",   Layer::MidFish,       BodyShape::MorayEel,      0x9B5F, 0x3F9A, 0xFF4C, 14, 0.95f},
  {"seahorse",       "琥珀海马",   Layer::MidFish,       BodyShape::Seahorse,      0xFD46, 0xFF0F, 0xFB28, 9,  0.60f},
  {"moon_jelly",     "冰青海月水母", Layer::TopJelly,    BodyShape::Jelly,         0x575F, 0xBFBF, 0xFFFF, 10, 0.55f},
  {"sakura_jelly",   "樱粉荧光水母", Layer::TopJelly,    BodyShape::Jelly,         0xFB78, 0xFDDD, 0xFF9F, 10, 0.52f},
  {"gold_jelly",     "琥珀金丝水母", Layer::TopJelly,    BodyShape::Jelly,         0xFE48, 0xFF53, 0xFFFF, 9,  0.56f},
  {"sakura_shrimp",  "樱花玻璃虾", Layer::BottomBenthic, BodyShape::SakuraShrimp,  0xFA8E, 0xFD57, 0xFF9E, 8,  0.72f},
  {"crystal_shrimp", "冰晶红白虾", Layer::BottomBenthic, BodyShape::CrystalShrimp, 0xFFFF, 0xF9E9, 0xAF9F, 8,  0.68f},
  {"fiddler_crab",   "霓虹招潮蟹", Layer::BottomBenthic, BodyShape::Crab,     0xFBC5, 0xFF0D, 0xFFBA, 9,  0.62f},
  {"hermit_crab",    "星螺寄居蟹", Layer::BottomBenthic, BodyShape::Hermit,   0xECEB, 0xFB4A, 0xFF37, 9,  0.55f},
};
static constexpr int SPECIES_COUNT = sizeof(SPECIES) / sizeof(SPECIES[0]);

struct Preset {
  const char *id;
  const char *name;
  const char *items;
};

static constexpr Preset PRESETS[] = {
  {"coral_classic",  "经典荧光珊瑚 (5)", "classic_ray,clownfish,angelfish,sakura_jelly,sakura_shrimp"},
  {"predator_chase", "深海掠食追逐 (5)", "neon_shark,barracuda,neon_tetra,clownfish,blue_tang"},
  {"titan_cruise",   "巨兽深蓝巡游 (4)", "whale_shark,sea_turtle,arowana,moon_jelly"},
  {"deep_jelly",     "深海极光水母 (4)", "moon_jelly,sakura_jelly,gold_jelly,neon_tetra"},
  {"silk_gallery",   "丝绸流光鱼阁 (4)", "betta_neon,goldfish_veil,lionfish,seahorse"},
  {"benthic_crab",   "珊瑚微景虾蟹 (5)", "fiddler_crab,hermit_crab,blue_tang,yellow_tang,moon_jelly"},
};
static constexpr int PRESET_COUNT = sizeof(PRESETS) / sizeof(PRESETS[0]);

struct DecorTheme {
  const char *id;
  const char *name;
  uint16_t waveC;
  uint16_t mistC;   // subtle seabed glow color
  uint16_t bedC;
  uint16_t plantA;
  uint16_t plantB;
  uint16_t accentC;
  uint8_t style;
};

static constexpr DecorTheme DECORS[] = {
  {"lush_grass",     "幽青丝带水草", 0x1B94, 0x01C4, 0x09AD, 0x0BD0, 0x579B, 0x7FBF, 0},
  {"staghorn_coral", "海扇荧光珊瑚", 0x3337, 0x10C4, 0x214C, 0xFAF2, 0x9B7F, 0x365F, 1},
  {"sakura_anemone", "幻樱海葵秘境", 0x7A16, 0x2084, 0x390C, 0xFAF7, 0xA35F, 0xFEBE, 2},
  {"bamboo_kelp",    "翠影竹韵海藻", 0x1BD0, 0x01C3, 0x09CA, 0x14B0, 0x6FBA, 0x9FFE, 3},
  {"crystal_cave",   "冰晶蓝洞圣殿", 0x25DF, 0x0165, 0x098E, 0x1BF9, 0x9FBF, 0xD7FF, 4},
  {"golden_reef",    "鎏金日落珊瑚", 0x7B26, 0x2901, 0x41E2, 0xEBCA, 0xFF33, 0xDD0E, 5},
  {"biolum_garden",  "极光荧光菇林", 0x4217, 0x10A4, 0x190B, 0x3E5B, 0xDA5F, 0x3EDA, 6},
  {"abyss_rocks",    "丁达尔深海岩", 0x1C97, 0x0144, 0x0A4E, 0x136E, 0x6F5F, 0x7FBF, 7},
  {"pure_holo",      "纯黑极简全息", 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 8},
};
static constexpr int DECOR_COUNT = sizeof(DECORS) / sizeof(DECORS[0]);

inline int findDecorIndex(const char *id) {
  if (!id) return 0;
  for (int i = 0; i < DECOR_COUNT; ++i) {
    if (std::strcmp(DECORS[i].id, id) == 0) return i;
  }
  return 0;
}

inline int findSpeciesIndex(const char *id) {
  if (!id) return -1;
  for (int i = 0; i < SPECIES_COUNT; ++i) {
    if (std::strcmp(SPECIES[i].id, id) == 0) return i;
  }
  if (std::strcmp(id, "purple_jelly") == 0) return findSpeciesIndex("sakura_jelly");
  if (std::strcmp(id, "cherry_shrimp") == 0) return findSpeciesIndex("sakura_shrimp");
  if (std::strcmp(id, "goldfish") == 0) return findSpeciesIndex("goldfish_veil");
  if (std::strcmp(id, "guppy") == 0 || std::strcmp(id, "swordtail") == 0 || std::strcmp(id, "tetra_gold") == 0) return findSpeciesIndex("neon_tetra");
  if (std::strcmp(id, "moonfish") == 0) return findSpeciesIndex("angelfish");
  return -1;
}

class Scene {
 public:
  static constexpr int kMaxCreatures = 8;
  static constexpr int kMaxFood = 24;
  static constexpr int kMaxBubbles = 18;
  static constexpr int kMaxRain = 12;
  static constexpr int kSpineNodes = 9;

  struct Creature {
    bool active = false;
    bool isCustom = false;
    bool isVectorCustom = false;
    bool isWing3D = false;
    int speciesIdx = 0;
    int customSlot = -1;
    Layer layer = Layer::MidFish;

    // 3D position & smooth bounded-steering kinematics
    float x = 108, y = 108, z = 0;
    float homeY = 108, homeZ = 0;
    float vx = 14, vy = 0;
    float speed = 16, cruise = 16;
    float heading = 0, yawRate = 0, pitch = 0, roll = 0;
    int cruiseDir = 1;
    float goalY = 108, goalTimer = 2.5f;
    float targetX = 108, targetY = 108;

    // Organic Burst-and-Coast gait + anatomical organ clocks
    float phase = 0, gillPhase = 0, pecPhase = 0, tailAmp = 0.85f;
    float gaitTime = 0, gaitPeriod = 2.4f;
    float pauseTimer = 0, spontaneousTimer = 4.0f;
    float chew = 0, growth = 1.0f;
    float bodyRadius = 15.0f;
    bool right = true;

    // 9-node Horizontal X-Z Distance-Constrained Spine Chain (eliminates robotic paper-flip!)
    float spx[kSpineNodes]{};
    float spy[kSpineNodes]{};
    float spz[kSpineNodes]{};
  };

  struct FoodItem { float x = 0, y = 0, vy = 0, age = 0; bool sinking = false, active = false; };
  struct Bubble { float x = 0, y = 0, speed = 10; int radius = 1; };
  struct RainDrop { float x = 0, y = 0, ripple = 0; bool active = false; };

  Creature creatures[kMaxCreatures]{};
  FoodItem food[kMaxFood]{};
  Bubble bubbles[kMaxBubbles]{};
  RainDrop rain[kMaxRain]{};
#if !defined(AQUARIUM_HOST_SIM)
  CustomFishStore::LoadedSprite customSprites[kMaxCreatures]{};
  CustomFishStore::LoadedVector customVectors[kMaxCreatures]{};
  String activeSpecList = PRESETS[0].items;
#else
  std::string activeSpecList = PRESETS[0].items;
#endif
  mutable ecoBio::BioCanvas bioCanvas;
  EcoLifecycle ecoState;
  EcoBoidsSchool boids;
  int decorIdx = 0;
  float glowScale = 1.05f;
  float speedScale = 1.0f;
  float time = 0;
  float worldCx = 0.12f, targetCx = 0.2f, nextCurrent = 6.0f;
  float fountainUntil = 0;
  uint32_t meals = 0;
  uint32_t lastMealTimeMs = 0;

  void setEcoMode(uint8_t mode) { ecoState.setMode(mode); }
  uint8_t getEcoMode() const { return ecoState.mode; }
  void setBoidCount(uint8_t count) {
    const uint8_t clamped = (count > EcoBoidsSchool::kMaxBoids) ? EcoBoidsSchool::kMaxBoids : count;
    boids.setCount(clamped);
    ecoState.setBoidCount(clamped);
  }
  uint8_t getBoidCount() const { return boids.count(); }
  float getAlgae() const { return ecoState.algae; }
  bool isEcoDirty() const { return ecoState.dirty; }
  void clearEcoDirty() { ecoState.clearDirty(); }

  void exportSnapshot(EcoSnapshot &out) const {
    ecoState.exportSnapshot(out);
    out.boidCount = boids.count();
    out.meals = std::max(meals, ecoState.meals);
    finalizeSnapshotCrc(out);
  }

  bool importSnapshot(const EcoSnapshot &in) {
    if (!ecoState.importSnapshot(in)) return false;
    boids.setCount(ecoState.boidCount);
    meals = ecoState.meals;
    return true;
  }

  bool hasBenthicCleaner() const {
    for (int i = 0; i < kMaxCreatures; ++i) {
      const auto &c = creatures[i];
      if (!c.active) continue;
      if (c.layer == Layer::BottomBenthic) return true;
      if (!c.isCustom && c.speciesIdx >= 0 && c.speciesIdx < SPECIES_COUNT) {
        const char *sid = SPECIES[c.speciesIdx].id;
        if (std::strcmp(sid, "sakura_shrimp") == 0 ||
            std::strcmp(sid, "cherry_shrimp") == 0 ||
            std::strcmp(sid, "crystal_shrimp") == 0 ||
            std::strcmp(sid, "hermit_crab") == 0) {
          return true;
        }
      }
    }
    return false;
  }

#if !defined(AQUARIUM_HOST_SIM)
  void begin(Preferences &prefs, CustomFishStore &store) {
    rng_ = esp_random() ? esp_random() : 12345;
    for (int i = 0; i < kMaxBubbles; ++i) {
      bubbles[i] = {rnd(14, 202), rnd(18, 202), rnd(7, 15), (i % 3 == 0) ? 2 : 1};
    }
    boids.reset(ecoState.boidCount, rng_ ^ 0xA5A55A5Au);
    decorIdx = findDecorIndex(prefs.getString("eco_decor", "lush_grass").c_str());
    glowScale = clampf(prefs.getFloat("eco_glow", 1.05f), 0.5f, 1.6f);
    speedScale = clampf(prefs.getFloat("eco_speed", 1.0f), 0.4f, 2.0f);
    applyRoster(prefs.getString("eco_list", PRESETS[0].items), store, nullptr);
  }

  void setTune(float glow, float speed, Preferences *prefs) {
    if (glow > 0.01f) glowScale = clampf(glow, 0.5f, 1.6f);
    if (speed > 0.01f) speedScale = clampf(speed, 0.4f, 2.0f);
    if (prefs) {
      prefs->putFloat("eco_glow", glowScale);
      prefs->putFloat("eco_speed", speedScale);
    }
  }

  void setDecor(const String &id, Preferences *prefs) {
    decorIdx = findDecorIndex(id.c_str());
    if (prefs) prefs->putString("eco_decor", DECORS[decorIdx].id);
  }

  const char *activeDecorId() const { return DECORS[decorIdx].id; }

  void applyRoster(const String &csv, CustomFishStore &store, Preferences *prefs) {
    for (auto &c : creatures) c.active = false;
    for (auto &cs : customSprites) cs.id = "";
    for (auto &cv : customVectors) { cv.id = ""; cv.strokeCount = 0; }

    int total = 0, jellies = 0, benthic = 0;
    String accepted;
    int start = 0;
    while (start < static_cast<int>(csv.length()) && total < kMaxCreatures) {
      int comma = csv.indexOf(',', start);
      if (comma < 0) comma = csv.length();
      String token = csv.substring(start, comma);
      token.trim();
      start = comma + 1;
      if (token.isEmpty()) continue;

      Creature c;
      c.active = true;
      c.phase = rnd(0, 6.28f);
      c.gillPhase = rnd(0, 6.28f);
      c.pecPhase = rnd(0, 6.28f);
      c.gaitPeriod = rnd(2.0f, 3.1f);
      c.gaitTime = rnd(0, c.gaitPeriod);
      c.spontaneousTimer = rnd(3.0f, 7.5f);
      c.cruiseDir = (total % 2 == 0) ? 1 : -1;
      c.right = (c.cruiseDir > 0);
      c.heading = c.right ? 0.0f : 3.14159265f;

      if (token.startsWith("custom:")) {
        const String cid = token.substring(7);
        if (store.loadVector(cid, customVectors[total])) {
          c.isCustom = true; c.isVectorCustom = true; c.customSlot = total;
          c.layer = static_cast<Layer>(customVectors[total].layer);
          c.cruise = 19.0f; c.bodyRadius = 16.0f;
        } else if (store.load(cid, customSprites[total])) {
          c.isCustom = true; c.isVectorCustom = false; c.customSlot = total;
          c.layer = static_cast<Layer>(customSprites[total].layer);
          c.cruise = 19.0f; c.bodyRadius = 15.0f;
        } else {
          continue;
        }
      } else {
        const int idx = findSpeciesIndex(token.c_str());
        if (idx < 0) continue;
        c.speciesIdx = idx;
        c.layer = SPECIES[idx].layer;
        const BodyShape sh = SPECIES[idx].shape;
        c.isWing3D = (sh == BodyShape::ClassicRay || sh == BodyShape::MantaRay || sh == BodyShape::SeaTurtle);
        c.roll = (sh == BodyShape::ClassicRay) ? 0.65f : (sh == BodyShape::MantaRay ? 0.56f : (sh == BodyShape::SeaTurtle ? 0.52f : 0.0f));
        c.cruise = SPECIES[idx].speed * 20.5f;
        c.bodyRadius = SPECIES[idx].baseSize * 1.55f;
      }

      // Stratified vertical & Z lanes so fish never pile up in the center
      if (c.layer == Layer::TopJelly) {
        if (jellies >= 2) continue;
        c.x = 52.0f + jellies * 108.0f; c.y = 40.0f + jellies * 20.0f; c.z = (jellies ? 12.0f : -12.0f);
        c.targetX = rnd(38, 178); c.targetY = rnd(32, 82);
        ++jellies;
      } else if (c.layer == Layer::BottomBenthic) {
        if (benthic >= 2) continue;
        c.x = 48.0f + benthic * 116.0f; c.y = 186.0f + benthic * 6.0f; c.z = 0;
        c.targetX = rnd(34, 182); c.targetY = c.y;
        ++benthic;
      } else {
        const float laneFrac = (total + 0.5f) / 6.5f;
        c.homeY = std::max(40.0f, std::min(168.0f, 38.0f + laneFrac * 126.0f));
        c.homeZ = ((total % 3) - 1) * (c.isWing3D ? 18.0f : 13.0f);
        c.x = c.right ? (40.0f + (total * 27) % 60) : (176.0f - (total * 27) % 60);
        c.y = c.homeY;
        c.z = c.homeZ;
        c.goalY = c.homeY;
        c.speed = c.cruise;
        c.vx = c.cruiseDir * c.cruise;
        // Initialize 9-node horizontal spine chain trailing behind head
        const float seg = spineSegLen(c);
        const float hx = reef::fastCos(c.heading), hz = reef::fastSin(c.heading);
        for (int i = 0; i < kSpineNodes; ++i) {
          c.spx[i] = c.x - hx * seg * i;
          c.spy[i] = c.y;
          c.spz[i] = c.z - hz * seg * i;
        }
      }

      creatures[total++] = c;
      if (!accepted.isEmpty()) accepted += ',';
      accepted += token;
    }

    if (total == 0) {
      activeSpecList = PRESETS[0].items;
      if (&csv != &activeSpecList) applyRoster(activeSpecList, store, prefs);
      return;
    }
    activeSpecList = accepted;
    if (prefs) prefs->putString("eco_list", activeSpecList);
  }
#else
  void beginHost(const char *csv = PRESETS[0].items, uint32_t seed = 12345) {
    rng_ = seed ? seed : 12345;
    for (int i = 0; i < kMaxBubbles; ++i) {
      bubbles[i] = {rnd(14, 202), rnd(18, 202), rnd(7, 15), (i % 3 == 0) ? 2 : 1};
    }
    boids.reset(ecoState.boidCount, rng_ ^ 0xA5A55A5Au);
    applyRosterHost(csv ? csv : PRESETS[0].items);
  }

  void setDecorId(const char *id) { decorIdx = findDecorIndex(id); }
  const char *activeDecorId() const { return DECORS[decorIdx].id; }

  void applyRosterHost(const char *csv) {
    for (auto &c : creatures) c.active = false;
    int total = 0, jellies = 0, benthic = 0;
    std::string accepted;
    std::string input = csv ? csv : "";
    size_t start = 0;
    while (start < input.size() && total < kMaxCreatures) {
      size_t comma = input.find(',', start);
      if (comma == std::string::npos) comma = input.size();
      std::string token = input.substr(start, comma - start);
      start = comma + 1;
      while (!token.empty() && (token.front() == ' ' || token.front() == '\t')) token.erase(token.begin());
      while (!token.empty() && (token.back() == ' ' || token.back() == '\t')) token.pop_back();
      if (token.empty()) continue;

      const int idx = findSpeciesIndex(token.c_str());
      if (idx < 0) continue;

      Creature c;
      c.active = true;
      c.speciesIdx = idx;
      c.layer = SPECIES[idx].layer;
      c.phase = rnd(0, 6.28f);
      c.gillPhase = rnd(0, 6.28f);
      c.pecPhase = rnd(0, 6.28f);
      c.gaitPeriod = rnd(2.0f, 3.1f);
      c.gaitTime = rnd(0, c.gaitPeriod);
      c.spontaneousTimer = rnd(3.0f, 7.5f);
      c.cruiseDir = (total % 2 == 0) ? 1 : -1;
      c.right = (c.cruiseDir > 0);
      c.heading = c.right ? 0.0f : 3.14159265f;
      const BodyShape sh = SPECIES[idx].shape;
      c.isWing3D = (sh == BodyShape::ClassicRay || sh == BodyShape::MantaRay || sh == BodyShape::SeaTurtle);
      c.roll = (sh == BodyShape::ClassicRay) ? 0.65f : (sh == BodyShape::MantaRay ? 0.56f : (sh == BodyShape::SeaTurtle ? 0.52f : 0.0f));
      c.cruise = SPECIES[idx].speed * 20.5f;
      c.bodyRadius = SPECIES[idx].baseSize * 1.55f;

      if (c.layer == Layer::TopJelly) {
        if (jellies >= 2) continue;
        c.x = 52.0f + jellies * 108.0f; c.y = 40.0f + jellies * 20.0f; c.z = (jellies ? 12.0f : -12.0f);
        c.targetX = rnd(38, 178); c.targetY = rnd(32, 82);
        ++jellies;
      } else if (c.layer == Layer::BottomBenthic) {
        if (benthic >= 2) continue;
        c.x = 48.0f + benthic * 116.0f; c.y = 186.0f + benthic * 6.0f; c.z = 0;
        c.targetX = rnd(34, 182); c.targetY = c.y;
        ++benthic;
      } else {
        const float laneFrac = (total + 0.5f) / 6.5f;
        c.homeY = std::max(40.0f, std::min(168.0f, 38.0f + laneFrac * 126.0f));
        c.homeZ = ((total % 3) - 1) * (c.isWing3D ? 18.0f : 13.0f);
        c.x = c.right ? (40.0f + (total * 27) % 60) : (176.0f - (total * 27) % 60);
        c.y = c.homeY;
        c.z = c.homeZ;
        c.goalY = c.homeY;
        c.speed = c.cruise;
        c.vx = c.cruiseDir * c.cruise;
        const float seg = spineSegLen(c);
        const float hx = reef::fastCos(c.heading), hz = reef::fastSin(c.heading);
        for (int i = 0; i < kSpineNodes; ++i) {
          c.spx[i] = c.x - hx * seg * i;
          c.spy[i] = c.y;
          c.spz[i] = c.z - hz * seg * i;
        }
      }
      creatures[total++] = c;
      if (!accepted.empty()) accepted += ',';
      accepted += token;
    }
    if (total == 0) {
      applyRosterHost(PRESETS[0].items);
      return;
    }
    activeSpecList = accepted;
  }
#endif

  int activeCount() const { int n = 0; for (const auto &c : creatures) if (c.active) ++n; return n; }
  int activeFoodCount() const { int n = 0; for (const auto &f : food) if (f.active) ++n; return n; }
  int feed(bool sinking) {
    int added = 0;
    for (int i = 0; i < kMaxFood && added < 4; ++i) {
      if (!food[i].active) {
        food[i] = {rnd(36, 180), sinking ? rnd(26, 40) : rnd(20, 30), sinking ? 26.0f : 6.5f, 0.0f, sinking, true};
        ++added;
      }
    }
    if (added > 0) {
      ecoState.onTankFeed(1.0f, activeCount());
      meals = std::max(meals, ecoState.meals);
    }
    return added;
  }
  void triggerFountain() { fountainUntil = time + 4.5f; }

  void update(float dt, bool isRaining) {
    const float rawDt = (std::isfinite(dt) && dt > 0.0f) ? dt : 0.0f;
    if (rawDt > 0.0f) {
      ecoState.step(rawDt, hasBenthicCleaner(), activeCount());
    }
    dt = std::max(0.001f, std::min(0.08f, rawDt * clampf(speedScale, 0.4f, 2.0f)));
    time += dt;
    if (time >= nextCurrent) {
      targetCx = rnd(-0.42f, 0.42f);
      nextCurrent = time + rnd(7.0f, 15.0f);
    }
    worldCx += (targetCx - worldCx) * std::min(1.0f, dt * 0.4f);

    for (auto &f : food) {
      if (!f.active) continue;
      f.age += dt;
      if (f.sinking) f.y = std::min(194.0f, f.y + f.vy * dt);
      else { f.y = std::min(168.0f, f.y + f.vy * dt); f.x += reef::fastSin(time * 2.5f + f.age) * 3.0f * dt; }
      if (f.age > 24.0f) f.active = false;
    }

    const bool fountain = time < fountainUntil;
    for (int i = 0; i < kMaxBubbles; ++i) {
      auto &b = bubbles[i];
      if (i >= 10 && !fountain) continue;
      b.y -= (fountain ? b.speed * 2.4f : b.speed) * dt;
      b.x += (worldCx * 5.0f + reef::fastSin(time * 2.6f + i) * 3.0f) * dt;
      if (b.y < 14.0f) { b.y = 202.0f; b.x = fountain ? rnd(86, 130) : rnd(14, 202); }
    }

    for (auto &r : rain) {
      if (isRaining && !r.active && rnd(0, 100) < 12) r = {rnd(18, 198), rnd(4, 16), 0.1f, true};
      if (!r.active) continue;
      if (r.y < 16.0f) r.y += 45.0f * dt;
      else { r.ripple += 16.0f * dt; if (r.ripple > 12.0f) r.active = false; }
    }

    // Update creatures with organic kinematics
    for (int ci = 0; ci < kMaxCreatures; ++ci) {
      auto &c = creatures[ci];
      if (!c.active) continue;
      if (c.chew > 0) c.chew = std::max(0.0f, c.chew - dt);

      const bool weakened = (ci < EcoLifecycle::kMaxFish && ecoState.fish[ci].weakened != 0);
      const float weakScale = weakened ? 0.45f : 1.0f;

      if (c.layer == Layer::TopJelly) {
        c.phase += dt * 1.45f * weakScale;
        const float dx = c.targetX - c.x, dy = c.targetY - c.y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < 14.0f || rnd(0, 1000) < 4) {
          c.targetX = rnd(34, 182); c.targetY = weakened ? rnd(70, 96) : rnd(30, 86);
        }
        const float pulse = -0.22f * reef::fastCos(c.phase * 1.57f - 0.85f);
        const float spd = 6.2f * weakScale * std::max(0.55f, std::min(1.0f, dist / 24.0f));
        const float dSafe = std::max(1.0f, dist);
        c.vx = approach(c.vx, (dx / dSafe) * spd + worldCx * 3.0f, 6.0f * dt);
        c.vy = approach(c.vy, (dy / dSafe) * spd + pulse * 16.0f, 6.0f * dt);
        c.x = clampf(c.x + c.vx * dt, 26.0f, 190.0f);
        c.y = clampf(c.y + c.vy * dt, 28.0f, 96.0f);
        continue;
      }

      if (c.layer == Layer::BottomBenthic) {
        c.phase += dt * 5.2f;
        int bestF = -1; float bestD = 1e9f;
        for (int fi = 0; fi < kMaxFood; ++fi) {
          if (!food[fi].active || !food[fi].sinking) continue;
          const float d = std::fabs(food[fi].x - c.x);
          if (d < bestD) { bestD = d; bestF = fi; }
        }
        if (bestF >= 0) {
          c.targetX = food[bestF].x;
          if (std::hypot(food[bestF].x - c.x, food[bestF].y - c.y) < 16.0f) {
            food[bestF].active = false; c.chew = 0.8f;
            ecoState.onFeed(ci, 0.35f);
            ++meals; lastMealTimeMs = nowMs();
          }
        } else if (std::fabs(c.targetX - c.x) < 6.0f) {
          c.pauseTimer -= dt;
          if (c.pauseTimer <= 0) { c.targetX = rnd(28, 188); c.pauseTimer = rnd(0.8f, 2.2f); }
        }
        const float dx = c.targetX - c.x;
        const float tvx = (std::fabs(dx) > 4.0f) ? ((dx > 0 ? 1.0f : -1.0f) * (bestF >= 0 ? 24.0f : 14.0f) * weakScale) : 0.0f;
        c.vx = approach(c.vx, tvx, 30.0f * dt);
        c.x = clampf(c.x + c.vx * dt, 24.0f, 192.0f);
        if (std::fabs(c.vx) > 1.5f) c.right = c.vx > 0;
        continue;
      }

      // === Layer 0: Organic Soul + Burst-and-Coast + Boids Separation + Horizontal X-Z Spine Chain ===
      if (c.pauseTimer > 0) c.pauseTimer = std::max(0.0f, c.pauseTimer - dt);
      c.spontaneousTimer -= dt;
      c.goalTimer -= dt;

      // 1. Food attraction
      int bestF = -1; float bestDist = 115.0f;
      for (int fi = 0; fi < kMaxFood; ++fi) {
        if (!food[fi].active || food[fi].sinking) continue;
        const float d = std::hypot(food[fi].x - c.x, food[fi].y - c.y);
        if (d < 14.0f) {
          food[fi].active = false; c.chew = 0.7f;
          c.growth = std::min(1.18f, c.growth + 0.015f);
          ecoState.onFeed(ci, 0.35f);
          ++meals; lastMealTimeMs = nowMs();
        } else if (d < bestDist) { bestDist = d; bestF = fi; }
      }

      // 2. Spontaneous mid-tank turns & curious hover (breaks robotic wall-to-wall pendulum!)
      if (c.spontaneousTimer <= 0 && bestF < 0) {
        const float rollA = rnd(0, 1);
        if (rollA < 0.34f && c.x > 60.0f && c.x < 156.0f) {
          c.cruiseDir = -c.cruiseDir;
          c.goalY = clampf(c.homeY + rnd(-34.0f, 34.0f), 38.0f, 168.0f);
        } else if (rollA < 0.62f && !c.isWing3D) {
          c.pauseTimer = rnd(0.75f, 1.55f);
        } else {
          c.goalY = clampf(c.homeY + rnd(-30.0f, 30.0f), 38.0f, 168.0f);
        }
        c.spontaneousTimer = rnd(3.8f, 8.2f);
      }

      // 3. Soft wall boundaries scaled by actual fish length so even swinging tails NEVER exit the screen!
      float snoutX = 86.0f, totalLocalX = 192.0f;
      spineLocalSpan(c, snoutX, totalLocalX);
      const float physLen = totalLocalX * creatureScale(c);
      const float edge = c.isWing3D ? 56.0f : clampf(physLen * 0.72f + 24.0f, 44.0f, 76.0f);
      if (c.cruiseDir > 0 && c.x > 216.0f - edge) {
        c.cruiseDir = -1;
        c.goalY = clampf(c.homeY + rnd(-28.0f, 28.0f), 38.0f, 168.0f);
      } else if (c.cruiseDir < 0 && c.x < edge) {
        c.cruiseDir = 1;
        c.goalY = clampf(c.homeY + rnd(-28.0f, 28.0f), 38.0f, 168.0f);
      }
      if (c.goalTimer <= 0) {
        c.goalY = clampf(c.homeY + rnd(-26.0f, 26.0f), 38.0f, 168.0f);
        c.goalTimer = rnd(3.0f, 5.8f);
      }

      float tx = (c.cruiseDir > 0) ? 198.0f : 18.0f;
      float ty = c.goalY;
      float excitement = 0.0f;
      if (bestF >= 0) {
        if (std::fabs(food[bestF].x - c.x) > 14.0f) c.cruiseDir = (food[bestF].x >= c.x) ? 1 : -1;
        tx = food[bestF].x; ty = food[bestF].y; excitement = 0.65f;
      } else if (weakened) {
        // Weakened fish gently descend and hide near bottom decor (y ~ 185..215 in 240-space -> 166..193 in 216-space)
        ty = clampf(174.0f + static_cast<float>(ci % 4) * 5.0f, 166.0f, 193.0f);
      }

      // 4. Boids Vertical Separation + Forward Yield (zero fish stacking / clipping!)
      float yieldBrake = 0.0f;
      for (int oi = 0; oi < kMaxCreatures; ++oi) {
        if (oi == ci || !creatures[oi].active || creatures[oi].layer != Layer::MidFish) continue;
        const auto &o = creatures[oi];
        const float dx = c.x - o.x, dy = c.y - o.y;
        const float d2D = std::hypot(dx, dy);
        const float safe = (c.bodyRadius + o.bodyRadius) * 1.25f;
        if (d2D < safe && d2D > 0.5f) {
          const float w = (safe - d2D) / safe;
          ty = clampf(ty + (dy >= 0 ? w * 44.0f : -w * 44.0f), 34.0f, 174.0f);
          if (dx * c.cruiseDir < 0) yieldBrake = std::max(yieldBrake, 0.35f * w);
        }
      }

      // 5. Burst-and-Coast Locomotion Gait
      c.gaitTime = std::fmod(c.gaitTime + dt * (1.0f + excitement * 0.6f), c.gaitPeriod);
      const float frac = c.gaitTime / c.gaitPeriod;
      const float duty = clampf(0.34f + excitement * 0.30f, 0.34f, 0.68f);
      const bool inBurst = frac < duty;
      const float burstEnv = inBurst ? reef::fastSin((frac / duty) * 3.14159265f) : 0.0f;

      const float pauseScale = (c.pauseTimer > 0 && excitement < 0.2f) ? 0.18f : 1.0f;
      const float turnSlow = 1.0f - 0.30f * std::min(1.0f, std::fabs(c.yawRate) / 1.9f);
      const float spdMult = (inBurst ? (1.02f + 0.34f * burstEnv) : 0.70f) * (1.0f + excitement * 0.40f) * (1.0f - yieldBrake) * pauseScale * turnSlow * weakScale;
      c.speed = approach(c.speed, c.cruise * spdMult, (inBurst ? 26.0f : 10.0f) * dt);

      // Continuous speed- & turn-coupled tail undulation (matches bio-behavior.js L930-932, zero sudden whip!)
      const float speedRatio = clampf(c.speed / std::max(8.0f, c.cruise), 0.18f, 1.6f);
      const float targetAmp = (c.pauseTimer > 0) ? 0.30f : clampf(0.34f + speedRatio * 0.56f + std::fabs(c.yawRate) * 0.10f, 0.32f, 1.05f);
      c.tailAmp = approach(c.tailAmp, targetAmp, 4.2f * dt);
      const float tailFreq = (c.pauseTimer > 0) ? 1.8f : (2.2f + speedRatio * 3.8f + std::fabs(c.yawRate) * 0.65f);
      c.phase += dt * tailFreq;
      c.gillPhase += dt * (2.6f + excitement * 2.4f);
      c.pecPhase += dt * ((c.pauseTimer > 0) ? 5.2f : 3.2f);

      // 6. Smooth Unhurried Horizontal X-Z 3D Arc Turning (graceful 0.9s-1.3s horseshoe turn, never a 0.2s flash!)
      const float steerX = tx - c.x;
      const float steerY = ty - c.y;
      const float zLim = c.isWing3D ? 28.0f : 24.0f;
      const float zPull = clampf((c.homeZ - c.z) * 0.50f, -zLim, zLim);
      const float desiredHeading = std::atan2(zPull, steerX);
      float err = wrapAngle(desiredHeading - c.heading);
      // Deterministically break 180-deg deadlock along open Z side so turns always arc smoothly in 3D!
      if (std::fabs(err) > 2.45f) err = (c.z >= 0 ? -1.0f : 1.0f) * 3.14159265f;
      const bool isLong = !c.isCustom && (SPECIES[c.speciesIdx].baseSize >= 13);
      const float baseYaw = c.isWing3D ? 1.35f : (isLong ? 1.55f : 2.15f);
      const float maxYaw = baseYaw + excitement * 0.35f;
      c.yawRate = approach(c.yawRate, clampf(err * 2.1f, -maxYaw, maxYaw), 4.6f * dt);
      c.heading = wrapAngle(c.heading + c.yawRate * dt);

      const float desiredPitch = clampf(std::atan2(steerY, std::max(42.0f, std::fabs(steerX))), -0.28f, 0.28f);
      c.pitch = approach(c.pitch, desiredPitch, 2.2f * dt);
      float targetRoll = clampf(-c.yawRate * 0.14f, -0.45f, 0.45f);
      if (c.isWing3D) {
        const BodyShape sh = SPECIES[c.speciesIdx].shape;
        const float baseRoll = (sh == BodyShape::ClassicRay) ? 0.65f : (sh == BodyShape::MantaRay ? 0.56f : 0.52f);
        targetRoll = clampf(baseRoll - c.yawRate * 0.45f, 0.18f, 1.05f);
      }
      c.roll += (targetRoll - c.roll) * std::min(1.0f, dt * 3.4f);

      const float cp = reef::fastCos(c.pitch), sp_ = reef::fastSin(c.pitch);
      const float ch = reef::fastCos(c.heading), sh = reef::fastSin(c.heading);
      c.vx = cp * ch * c.speed;
      c.vy = sp_ * c.speed;
      const float hardMargin = c.isWing3D ? 36.0f : clampf(physLen * 0.42f + 12.0f, 24.0f, 44.0f);
      c.x = clampf(c.x + c.vx * dt, hardMargin, 216.0f - hardMargin);
      c.y = clampf(c.y + c.vy * dt + reef::fastSin(time * 1.9f + ci * 1.7f) * 1.1f * dt, 30.0f, weakened ? 194.0f : 178.0f);
      c.z = clampf(c.z + cp * sh * c.speed * dt, -zLim, zLim);
      c.right = (ch >= 0);

      if (!c.isWing3D) {
        updateSpineChain(c);
      }
    }

    // Step lightweight neon boids school with predator / large-creature scatter
    if (boids.count() > 0) {
      BoidThreat threats[kMaxCreatures];
      int threatCount = 0;
      constexpr float kWorldTo240 = 240.0f / static_cast<float>(Aquarium::kSize);
      for (int ci = 0; ci < kMaxCreatures; ++ci) {
        const auto &c = creatures[ci];
        if (!c.active) continue;
        bool isPred = false;
        float rad = c.bodyRadius * kWorldTo240;
        if (!c.isCustom && c.speciesIdx >= 0 && c.speciesIdx < SPECIES_COUNT) {
          const BodyShape sh = SPECIES[c.speciesIdx].shape;
          if (sh == BodyShape::NeonShark || sh == BodyShape::WhaleShark ||
              sh == BodyShape::Barracuda || sh == BodyShape::MorayEel ||
              sh == BodyShape::MantaRay) {
            isPred = true;
          }
          if (SPECIES[c.speciesIdx].baseSize >= 13) {
            rad = std::max(rad, 15.0f);
          }
        }
        threats[threatCount++] = {c.x * kWorldTo240, c.y * kWorldTo240, rad, isPred};
      }
      boids.step(dt, threats, threatCount);
    }
  }

#if !defined(AQUARIUM_HOST_SIM)
  void render(GFXcanvas16 &canvas, float dayPhase, bool showClock, int clkH, int clkM, bool clkOk) {
    renderNative(canvas.getBuffer(), Aquarium::kSize, dayPhase, showClock, clkH, clkM, clkOk);
  }
#endif

  void renderNative(uint16_t *buf, int W, float /*dayPhase*/, bool showClock, int clkH, int clkM, bool clkOk, uint32_t (*nowUsFn)() = nullptr, uint32_t *stageUs = nullptr) {
    if (!buf || W <= 0) return;
    stride_ = W;
    coordScale_ = static_cast<float>(W) / static_cast<float>(Aquarium::kSize);
    bioCanvas.bind(buf, W);

    std::memset(buf, 0, static_cast<size_t>(W) * W * sizeof(uint16_t));

    auto stamp = [&]() -> uint32_t { return nowUsFn ? nowUsFn() : 0u; };
    uint32_t t0 = stamp();
    const auto &dec = DECORS[decorIdx];
    if (dec.style != 8) drawNeonDecorBack(buf, dec);
    uint32_t t1 = stamp();
    if (stageUs) stageUs[1] = t1 - t0; // kBg

    if (ecoState.algae > 0.15f) drawBenthicAlgae();
    uint32_t t2 = stamp();
    if (stageUs) stageUs[2] = t2 - t1; // kAlgae

    for (const auto &r : rain) {
      if (!r.active) continue;
      const int rx = sx(r.x), ry = sy(r.y);
      if (r.y < 16.0f) bioCanvas.drawAaSeg(float(rx), float(ry - 3), float(rx), float(ry), 0x9F3F, 0.7f);
      else bioCanvas.drawAaSeg(float(rx - sx(r.ripple)), float(sy(16.0f)), float(rx + sx(r.ripple)), float(sy(16.0f)), 0x7FBF, 0.55f);
    }

    for (int i = 0; i < kMaxBubbles; ++i) {
      if (i >= 10 && time >= fountainUntil) break;
      drawGlowCircle(buf, sx(bubbles[i].x), sy(bubbles[i].y), bubbles[i].radius + 1, 0x575F);
    }

    for (const auto &f : food) {
      if (!f.active) continue;
      bioCanvas.drawGlowDot(sx(f.x), sy(f.y), f.sinking ? 0xFC84 : 0xFF4C);
    }
    uint32_t t3 = stamp();
    if (stageUs) stageUs[5] = t3 - t2; // kParticles

    // Depth-sort creatures back-to-front (+z far -> -z near)
    int order[kMaxCreatures];
    int nActive = 0;
    for (int i = 0; i < kMaxCreatures; ++i) if (creatures[i].active) order[nActive++] = i;
    for (int i = 1; i < nActive; ++i) {
      int key = order[i], j = i - 1;
      while (j >= 0 && creatures[order[j]].z < creatures[key].z) { order[j + 1] = order[j]; --j; }
      order[j + 1] = key;
    }

    // Mid-water schooling neon boids drawn before Bloom so they pick up natural neon glow
    if (boids.count() > 0) {
      boids.draw(bioCanvas, glowScale);
    }
    uint32_t t4 = stamp();
    if (stageUs) stageUs[4] = t4 - t3; // kBoids

    for (int k = 0; k < nActive; ++k) {
      const auto &c = creatures[order[k]];
      if (c.isCustom) {
#if !defined(AQUARIUM_HOST_SIM)
        if (c.isVectorCustom) drawCustomVector(buf, c);
        else drawCustomSpriteNative(buf, c);
#endif
      } else {
        drawNeonSpecies(buf, c);
      }
    }

    if (dec.style != 8) drawNeonDecorFront(buf, dec);
    uint32_t t5 = stamp();
    if (stageUs) stageUs[3] = t5 - t4; // kAnimals

    // Translucent 60x60 optical Bloom scaled live by Studio glowSlider (default 1.05 -> 0.61)
    bioCanvas.applyBloom60(clampf(0.58f * glowScale, 0.18f, 1.15f));
    uint32_t t6 = stamp();
    if (stageUs) stageUs[6] = t6 - t5; // kBloom

    if (showClock && clkOk) drawMiniClock(buf, W - 31, 6, clkH, clkM, 0x5EBD);
    uint32_t t7 = stamp();
    if (stageUs) stageUs[7] = t7 - t6; // kHud
  }

 private:
  int stride_ = Aquarium::kSize;
  float coordScale_ = 1.0f;
  uint32_t rng_ = 12345;

  inline uint32_t nowMs() const {
#if !defined(AQUARIUM_HOST_SIM)
    return millis();
#else
    return static_cast<uint32_t>(time * 1000.0f);
#endif
  }

  void drawBenthicAlgae() const {
    const float t = clampf((ecoState.algae - 0.15f) / 0.85f, 0.0f, 1.0f);
    if (t <= 0.01f) return;
    const int count = 5 + static_cast<int>(t * 13.0f);
    const float gain = 0.24f + 0.38f * t;
    const float yBase = static_cast<float>(stride_ - 2);
    static constexpr uint16_t kAlgaeCols[3] = {0x1688, 0x274A, 0x47EC};
    for (int i = 0; i < count; ++i) {
      const float rx = (16.0f + (static_cast<float>(i) + 0.5f) * (184.0f / static_cast<float>(count))) * coordScale_;
      const float h = (7.0f + static_cast<float>((i * 7) % 11) + 10.0f * t) * coordScale_;
      const float sw1 = reef::fastSin(time * 1.15f + i * 0.9f) * (2.6f * coordScale_);
      const float sw2 = reef::fastSin(time * 1.45f + i * 1.3f + 0.8f) * (4.4f * coordScale_);
      const float mx = rx + sw1;
      const float my = yBase - h * 0.52f;
      const float tx = rx + sw2;
      const float ty = yBase - h;
      const uint16_t col = kAlgaeCols[i % 3];
      bioCanvas.drawAaSeg(rx, yBase, mx, my, col, gain * 0.85f, false, false);
      bioCanvas.drawAaSeg(mx, my, tx, ty, col, gain, false, false);
    }
  }

  inline int sx(float x) const { return static_cast<int>(x * coordScale_); }
  inline int sy(float y) const { return static_cast<int>(y * coordScale_); }
  static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
  static inline float approach(float a, float b, float d) { return a + clampf(b - a, -d, d); }
  static inline float wrapAngle(float a) { return std::atan2(std::sin(a), std::cos(a)); }

  float rnd(float lo, float hi) {
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
    return lo + (rng_ / 4294967295.0f) * (hi - lo);
  }

  // Isotropic 1:1 local-to-world scale & spine geometry (eliminates 1.6x horizontal squashing!)
  static float creatureScale(const Creature &c) {
    if (c.isCustom) return 0.23f * c.growth;
    return (SPECIES[c.speciesIdx].baseSize * 0.0265f) * c.growth;
  }

  static void spineLocalSpan(const Creature &c, float &snoutX, float &totalLocalX) {
    if (c.isCustom) { snoutX = 86.0f; totalLocalX = 176.0f; return; }
    const BodyShape sh = SPECIES[c.speciesIdx].shape;
    if (sh == BodyShape::Seahorse) { snoutX = 42.0f; totalLocalX = 80.0f; return; }
    if (sh == BodyShape::Puffer)   { snoutX = 68.0f; totalLocalX = 152.0f; return; }
    if (sh == BodyShape::WhaleShark || sh == BodyShape::Arowana || sh == BodyShape::NeonShark ||
        sh == BodyShape::Barracuda  || sh == BodyShape::MorayEel) {
      snoutX = 104.0f; totalLocalX = 212.0f; return;
    }
    snoutX = 86.0f; totalLocalX = 192.0f;
  }

  static float spineSegLen(const Creature &c) {
    float snoutX = 86.0f, totalLocalX = 192.0f;
    spineLocalSpan(c, snoutX, totalLocalX);
    // Exact 1:1 X/Y aspect ratio: total physical spine length == totalLocalX * creatureScale(c)!
    return (totalLocalX * creatureScale(c)) / static_cast<float>(kSpineNodes - 1);
  }

  static void updateSpineChain(Creature &c) {
    c.spx[0] = c.x; c.spy[0] = c.y; c.spz[0] = c.z;
    const float seg = spineSegLen(c);
    // Species-tuned joint flexibility (matches bio-behavior.js L246-247: graceful S/C curve instead of stiff tail snap!)
    float maxJoint = 0.34f;
    if (!c.isCustom) {
      const BodyShape sh = SPECIES[c.speciesIdx].shape;
      if (sh == BodyShape::MorayEel) maxJoint = 0.28f;
      else if (SPECIES[c.speciesIdx].baseSize >= 13) maxJoint = 0.21f;
      else if (sh == BodyShape::Puffer || sh == BodyShape::Seahorse) maxJoint = 0.22f;
    }
    float prevYaw = wrapAngle(c.heading + 3.14159265f);
    for (int i = 1; i < kSpineNodes; ++i) {
      float yaw = std::atan2(c.spz[i] - c.spz[i - 1], c.spx[i] - c.spx[i - 1]);
      const float diff = wrapAngle(yaw - prevYaw);
      if (std::fabs(diff) > maxJoint) yaw = wrapAngle(prevYaw + (diff > 0 ? maxJoint : -maxJoint));
      const float dy = clampf(c.spy[i] - c.spy[i - 1], -seg * 0.28f, seg * 0.28f);
      const float hSeg = std::sqrt(std::max(0.01f, seg * seg - dy * dy));
      c.spx[i] = c.spx[i - 1] + reef::fastCos(yaw) * hSeg;
      c.spz[i] = c.spz[i - 1] + reef::fastSin(yaw) * hSeg;
      c.spy[i] = c.spy[i - 1] + dy * 0.92f;
      prevYaw = yaw;
    }
  }

  // Max-Blending RGB565 (identical to Studio 'lighten' & ReefScene.h: crisp color, ZERO white blowout!)
  static inline uint16_t max565(uint16_t a, uint16_t b) {
    const uint32_t r = std::max(a >> 11, b >> 11);
    const uint32_t g = std::max((a >> 5) & 63u, (b >> 5) & 63u);
    const uint32_t bl = std::max(a & 31u, b & 31u);
    return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
  }

  static inline uint16_t scale565(uint16_t c, uint32_t num8) {
    // num8 in [0..256]
    const uint32_t r = (((c >> 11) & 31u) * num8) >> 8;
    const uint32_t g = (((c >> 5) & 63u) * num8) >> 8;
    const uint32_t b = ((c & 31u) * num8) >> 8;
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
  }

  inline void putMaxPx(uint16_t *buf, int x, int y, uint16_t col) const {
    if (!col || static_cast<unsigned>(x) >= static_cast<unsigned>(stride_) ||
        static_cast<unsigned>(y) >= static_cast<unsigned>(stride_)) return;
    uint16_t &p = buf[y * stride_ + x];
    const uint16_t m = max565(p, col);
    if (m != p) p = m;
  }

  // Sub-pixel 8-level coverage AA neon stroke with soft 1px halo (ReefScene.h style, zero jaggies, zero blowout!)
  void drawAaSeg(uint16_t *buf, float x0, float y0, float x1, float y1, uint16_t col, float gain = 1.0f) const {
    if (gain <= 0.02f || !col) return;
    col = ecoBio::cal565(col);
    const uint32_t g256 = static_cast<uint32_t>(clampf(gain, 0.0f, 1.0f) * 256.0f);
    uint16_t levels[9];
    for (int i = 0; i <= 8; ++i) levels[i] = scale565(col, (g256 * static_cast<uint32_t>(i)) >> 3);
    const uint16_t halo = scale565(col, (g256 * 56u) >> 8); // ~22% soft outer glow

    const bool steep = std::fabs(y1 - y0) > std::fabs(x1 - x0);
    if (steep) { std::swap(x0, y0); std::swap(x1, y1); }
    if (x0 > x1) { std::swap(x0, x1); std::swap(y0, y1); }

    const int major = static_cast<int>(std::lround(x0 * 256.0f));
    const int run = static_cast<int>(std::lround(x1 * 256.0f)) - major;
    const int minor = static_cast<int>(std::lround(y0 * 256.0f));
    const int rise = static_cast<int>(std::lround(y1 * 256.0f)) - minor;
    const int start = (major + 128) >> 8;
    const int end = (major + run + 128) >> 8;
    const int slope = run ? (rise * 256) / run : 0;
    int frac = minor + ((start * 256 - major) * slope) / 256;

    for (int colIdx = start; colIdx <= end; ++colIdx) {
      const int row = frac >> 8;
      const int cov = std::min(8, ((frac & 255) + 16) >> 5);
      if (steep) {
        putMaxPx(buf, row - 1, colIdx, halo);
        putMaxPx(buf, row,     colIdx, levels[8 - cov]);
        putMaxPx(buf, row + 1, colIdx, levels[cov]);
        putMaxPx(buf, row + 2, colIdx, halo);
      } else {
        putMaxPx(buf, colIdx, row - 1, halo);
        putMaxPx(buf, colIdx, row,     levels[8 - cov]);
        putMaxPx(buf, colIdx, row + 1, levels[cov]);
        putMaxPx(buf, colIdx, row + 2, halo);
      }
      frac += slope;
    }
  }

  void fillPolyMax(uint16_t *buf, const float *px, const float *py, int n, uint16_t col, uint32_t alpha256 = 46) const {
    if (n < 3) return;
    col = ecoBio::cal565(col);
    const uint16_t fillC = scale565(col, alpha256);
    if (!fillC) return;
    const int W = stride_;
    int minY = W, maxY = 0;
    for (int i = 0; i < n; ++i) {
      const int iy = static_cast<int>(py[i]);
      if (iy < minY) minY = iy;
      if (iy > maxY) maxY = iy;
    }
    minY = std::max(0, minY);
    maxY = std::min(W - 1, maxY);
    int cuts[32];
    for (int y = minY; y <= maxY; ++y) {
      const float fy = static_cast<float>(y) + 0.5f;
      int cnt = 0;
      for (int i = 0, j = n - 1; i < n; j = i++) {
        if ((py[j] > fy) != (py[i] > fy)) {
          if (cnt < 32) cuts[cnt++] = static_cast<int>(px[j] + (fy - py[j]) * (px[i] - px[j]) / (py[i] - py[j]));
        }
      }
      std::sort(cuts, cuts + cnt);
      uint16_t *row = buf + y * W;
      for (int i = 0; i + 1 < cnt; i += 2) {
        const int x0 = std::max(0, cuts[i]), x1 = std::min(W - 1, cuts[i + 1]);
        for (int x = x0; x <= x1; ++x) row[x] = max565(row[x], fillC);
      }
    }
  }

  void drawGlowDot(uint16_t *buf, int cx, int cy, uint16_t col) const {
    const uint16_t halo = scale565(col, 80);
    putMaxPx(buf, cx, cy, col);
    putMaxPx(buf, cx - 1, cy, halo); putMaxPx(buf, cx + 1, cy, halo);
    putMaxPx(buf, cx, cy - 1, halo); putMaxPx(buf, cx, cy + 1, halo);
  }

  void drawGlowCircle(uint16_t *buf, int cx, int cy, int r, uint16_t col) const {
    if (r <= 1) { drawGlowDot(buf, cx, cy, col); return; }
    const uint16_t dim = scale565(col, 140);
    for (int i = 0; i < 8; ++i) {
      const float a = i * 0.785398f;
      putMaxPx(buf, cx + int(reef::fastCos(a) * r), cy + int(reef::fastSin(a) * r), dim);
    }
  }

  void drawMiniClock(uint16_t *buf, int x0, int y0, int hh, int mm, uint16_t col) const {
    static constexpr uint8_t kDigits[10][5] = {
      {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
      {7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7}
    };
    const int d[4] = {(hh / 10) % 10, hh % 10, (mm / 10) % 10, mm % 10};
    int cx = x0;
    for (int k = 0; k < 4; ++k) {
      if (k == 2) { putMaxPx(buf, cx, y0 + 1, col); putMaxPx(buf, cx, y0 + 3, col); cx += 3; }
      for (int r = 0; r < 5; ++r)
        for (int c = 0; c < 3; ++c)
          if (kDigits[d[k]][r] & (4 >> c)) putMaxPx(buf, cx + c, y0 + r, col);
      cx += 5;
    }
  }

  // Ribbon kelp blade (tapered dual-edge luminous silk ribbon instead of stick lines!)
  void drawRibbonBlade(uint16_t *buf, float rootX, float h, float wMax, float ph, float freq, uint16_t col, float gain) const {
    constexpr int S = 6;
    float lx[S + 1], ly[S + 1], rx[S + 1], ry[S + 1];
    for (int k = 0; k <= S; ++k) {
      const float u = k / float(S);
      const float sw = (reef::fastSin(time * freq - u * 2.5f + ph) * 9.5f + worldCx * 9.0f) * u * u;
      const float cx = (rootX + sw) * coordScale_;
      const float cy = (214.0f - h * u) * coordScale_;
      const float w = reef::fastSin(u * 3.14159265f) * wMax * coordScale_;
      lx[k] = cx - w; ly[k] = cy;
      rx[k] = cx + w; ry[k] = cy;
    }
    // Build closed polygon for soft translucent fill
    float px[2 * (S + 1)], py[2 * (S + 1)];
    for (int k = 0; k <= S; ++k) { px[k] = lx[k]; py[k] = ly[k]; }
    for (int k = 0; k <= S; ++k) { px[S + 1 + k] = rx[S - k]; py[S + 1 + k] = ry[S - k]; }
    fillPolyMax(buf, px, py, 2 * (S + 1), col, static_cast<uint32_t>(gain * 38.0f));
    for (int k = 1; k <= S; ++k) {
      drawAaSeg(buf, lx[k - 1], ly[k - 1], lx[k], ly[k], col, gain);
      drawAaSeg(buf, rx[k - 1], ry[k - 1], rx[k], ry[k], col, gain * 0.85f);
    }
  }

  void drawNeonDecorBack(uint16_t *buf, const DecorTheme &dec) const {
    const int W = stride_;
    // 1. Ultra-subtle dark seabed glow (Preference 2A: keep benthic creatures crisp & high-contrast)
    if (dec.mistC) {
      const uint16_t calMist = ecoBio::cal565(dec.mistC);
      const int y0 = W - 40;
      for (int y = y0; y < W; ++y) {
        const uint32_t g = static_cast<uint32_t>((y - y0) * 115 / 40);
        const uint16_t rc = scale565(calMist, g);
        if (!rc) continue;
        uint16_t *row = buf + y * W;
        for (int x = 0; x < W; ++x) row[x] = rc;
      }
    }

    // 2. Soft top water surface ripple
    float px0 = 0, py0 = sy(12.0f);
    for (int x = 16; x <= W; x += 16) {
      const float py = sy(12.0f) + reef::fastSin(time * 1.6f + x * 0.055f) * 1.8f;
      drawAaSeg(buf, px0, py0, float(x), py, dec.waveC, 0.42f);
      px0 = float(x); py0 = py;
    }

    // 3. Soft distant mountain ridge silhouette (translucent fill + soft edge)
    static constexpr float rX[8] = {0, 0, 42, 92, 146, 192, 216, 216};
    static constexpr float rY[8] = {216, 194, 178, 192, 176, 188, 184, 216};
    float fpx[8], fpy[8];
    for (int i = 0; i < 8; ++i) { fpx[i] = rX[i] * coordScale_; fpy[i] = rY[i] * coordScale_; }
    fillPolyMax(buf, fpx, fpy, 8, dec.bedC, 28);
    for (int i = 1; i < 6; ++i) drawAaSeg(buf, fpx[i], fpy[i], fpx[i + 1], fpy[i + 1], dec.bedC, 0.48f);

    // 4. Theme-specific glowing flora / crystals / mushrooms (restrained alpha so fish stay the star)
    if (dec.style == 4) {
      static constexpr float cx[] = {18, 36, 180, 198};
      static constexpr float ch[] = {52, 32, 34, 56};
      for (int i = 0; i < 4; ++i) {
        const float bx = cx[i] * coordScale_, by = float(W - 2), h = ch[i] * coordScale_, tilt = (i < 2) ? 7.0f : -7.0f;
        float polyX[4] = {bx - 7, bx + tilt, bx + 7, bx};
        float polyY[4] = {by, by - h, by, by};
        fillPolyMax(buf, polyX, polyY, 3, dec.plantA, 42);
        drawAaSeg(buf, bx - 7, by, bx + tilt, by - h, dec.plantB, 0.56f);
        drawAaSeg(buf, bx + 7, by, bx + tilt, by - h, dec.plantB, 0.56f);
        drawAaSeg(buf, bx, by, bx + tilt, by - h, dec.accentC, 0.45f);
      }
    } else if (dec.style == 6) {
      static constexpr float mx[] = {28, 64, 112, 160, 190};
      static constexpr float mh[] = {30, 19, 24, 20, 32};
      for (int i = 0; i < 5; ++i) {
        const float sw = reef::fastSin(time * 1.1f + i) * 2.2f;
        const float bx = mx[i] * coordScale_, by = float(W - 4), tx = bx + sw, ty = (210.0f - mh[i]) * coordScale_;
        drawAaSeg(buf, bx, by, tx, ty, dec.plantA, 0.46f);
        const uint16_t capC = (i & 1) ? dec.plantB : dec.accentC;
        float cpx[5] = {tx - 11, tx - 6, tx, tx + 6, tx + 11};
        float cpy[5] = {ty, ty - 6, ty - 8, ty - 6, ty};
        fillPolyMax(buf, cpx, cpy, 5, capC, 46);
        for (int k = 0; k < 4; ++k) drawAaSeg(buf, cpx[k], cpy[k], cpx[k + 1], cpy[k + 1], capC, 0.62f);
        drawAaSeg(buf, cpx[0], cpy[0], cpx[4], cpy[4], capC, 0.42f);
      }
    } else {
      static constexpr float roots[]   = {14, 26, 44, 172, 190, 204};
      static constexpr float heights[] = {68, 52, 34, 36, 56, 72};
      static constexpr float widths[]  = {2.6f, 2.2f, 1.8f, 1.8f, 2.3f, 2.7f};
      for (int i = 0; i < 6; ++i) {
        const uint16_t col = (i & 1) ? dec.plantB : dec.plantA;
        drawRibbonBlade(buf, roots[i], heights[i], widths[i], i * 1.3f, 0.9f + (i % 3) * 0.14f, col, (i % 2 == 0) ? 0.36f : 0.28f);
      }
    }

    for (int i = 0; i < 6; ++i) {
      const int spx = 18 + ((i * 37 + int(reef::fastSin(time * 0.5f + i) * 14) + W - 36) % (W - 36));
      const int spy = W - 20 - (int(time * (4.5f + (i % 3) * 1.8f) + i * 31) % (W - 60));
      drawGlowDot(buf, spx, spy, scale565((i & 1) ? dec.accentC : dec.plantB, 145));
    }
  }

  void drawNeonDecorFront(uint16_t *buf, const DecorTheme &dec) const {
    static constexpr float fx[] = {10, 22, 194, 206};
    for (int i = 0; i < 4; ++i) {
      const float sw = reef::fastSin(time * 1.4f + i * 1.4f) * 3.0f;
      drawAaSeg(buf, sx(fx[i]), float(stride_ - 1), sx(fx[i]) + sw, float(stride_ - 16 - (i % 2) * 5), dec.plantB, 0.48f);
    }
  }

  // Project local fish vertex (lx, ly) onto the 9-node Horizontal X-Z Spine Chain with exact 1:1 aspect ratio!
  void projectSpineVertex(const Creature &c, float lx, float ly, float scale, float &outX, float &outY) const {
    float snoutX = 86.0f, totalLocalX = 192.0f;
    spineLocalSpan(c, snoutX, totalLocalX);
    const float uRaw = (snoutX - lx) / totalLocalX;
    const float u = clampf(uRaw, 0.0f, 1.0f);
    const float fIdx = u * (kSpineNodes - 1);
    const int i0 = std::min(kSpineNodes - 2, static_cast<int>(fIdx));
    const float frac = fIdx - i0;

    const float cx = c.spx[i0] + (c.spx[i0 + 1] - c.spx[i0]) * frac;
    const float cy = c.spy[i0] + (c.spy[i0 + 1] - c.spy[i0]) * frac;
    const float cz = c.spz[i0] + (c.spz[i0 + 1] - c.spz[i0]) * frac;

    const int ia = std::max(0, i0 - 1), ib = std::min(kSpineNodes - 1, i0 + 2);
    float tx = c.spx[ia] - c.spx[ib], tz = c.spz[ia] - c.spz[ib];
    const float len = std::hypot(tx, tz);
    if (len > 1e-4f) { tx /= len; tz /= len; } else { tx = 1.0f; tz = 0.0f; }
    // Lateral horizontal normal perpendicular to spine in X-Z plane (dorsal fin always upright!)
    const float rx = tz, rz = -tx;

    const float extraDist = (u - uRaw) * (totalLocalX * scale);
    const float swish = (0.4f + 8.5f * u * u) * c.tailAmp * reef::fastSin(c.phase - 4.8f * u) * scale;
    const float wx = cx + tx * extraDist + rx * swish;
    const float wy = cy + ly * scale;
    const float wz = cz + tz * extraDist + rz * swish;

    const float persp = 240.0f / std::max(95.0f, wz + 240.0f);
    const float half = stride_ * 0.5f;
    outX = half + (wx * coordScale_ - half) * persp;
    outY = half + (wy * coordScale_ - half) * persp;
  }

  // Project 3D glider (Classic Ray, Manta Ray, Sea Turtle) with full orthonormal basis, bank roll & explicit Z-dome!
  // wallOffset carries explicit local Z elevation (dome/plastron/flipper-stroke) when >= -900;
  // for ray wings we add organic travelling-wave flap automatically when applyFlap == true.
  void projectWing3DVertex(const Creature &c, float lx, float ly, float lz, float scale, bool applyFlap, float &outX, float &outY) const {
    const float cp = reef::fastCos(c.pitch), sp_ = reef::fastSin(c.pitch);
    const float ch = reef::fastCos(c.heading), sh = reef::fastSin(c.heading);
    const float fx = cp * ch, fy = sp_, fz = cp * sh;
    const float hLen = std::hypot(fx, fz);
    const float r0x = hLen > 0.05f ? fz / hLen : 1.0f, r0z = hLen > 0.05f ? -fx / hLen : 0.0f;
    // Screen-UP dorsal normal (-Y is up on screen!) so +zElev domes UPWARD and +roll tilts dorsal back toward viewer!
    const float u0x = -fy * r0z, u0y = -(fz * r0x - fx * r0z), u0z = fy * r0x;
    const float cr = reef::fastCos(c.roll), sr = reef::fastSin(c.roll);
    const float rx = r0x * cr - u0x * sr, ry = -u0y * sr, rz = r0z * cr - u0z * sr;
    const float ux = r0x * sr + u0x * cr, uy = u0y * cr, uz = r0z * sr + u0z * cr;

    float yLat = ly;
    float zElev = lz;
    if (applyFlap) {
      const float wingSpan = clampf(std::fabs(ly) / 68.0f, 0.0f, 1.0f);
      const float rear = clampf((60.0f - lx) / 140.0f, 0.0f, 1.0f);
      const float flap = wingSpan * std::sqrt(wingSpan) * 26.0f * c.tailAmp * reef::fastSin(c.phase * 0.85f - wingSpan * 1.65f - rear * 0.9f);
      const float dome = (wingSpan < 0.36f) ? (1.0f - wingSpan / 0.36f) * 8.5f * reef::fastCos(clampf(lx / 58.0f, -1.0f, 1.0f) * 1.45f) : 0.0f;
      yLat *= 1.0f - (flap / 36.0f) * (flap / 36.0f) * 0.14f;
      zElev += flap + dome;
    }

    const float px_ = lx * scale, py_ = zElev * scale, pz_ = yLat * scale;
    const float wx = c.x + fx * px_ + ux * py_ + rx * pz_;
    const float wy = c.y + fy * px_ + uy * py_ + ry * pz_;
    const float wz = c.z + fz * px_ + uz * py_ + rz * pz_;

    const float persp = 240.0f / std::max(85.0f, wz + 240.0f);
    const float half = stride_ * 0.5f;
    outX = half + (wx * coordScale_ - half) * persp;
    outY = half + (wy * coordScale_ - half) * persp;
  }

  void drawNeonSpecies(uint16_t *buf, const Creature &c) const {
    const auto &sp = SPECIES[c.speciesIdx];
    const float depthFade = clampf(1.04f - (c.z + 28.0f) / 180.0f, 0.72f, 1.0f);

    if (c.layer == Layer::TopJelly) {
      ecoBio::drawAnatomicalJelly(bioCanvas, c.x * coordScale_, c.y * coordScale_,
                                  sp.baseSize * c.growth * coordScale_, c.phase, worldCx,
                                  sp.primary, sp.secondary, sp.accent, depthFade);
      return;
    }

    if (c.layer == Layer::BottomBenthic) {
      ecoBio::drawAnatomicalBenthic(bioCanvas, static_cast<int>(sp.shape),
                                    c.x * coordScale_, c.y * coordScale_,
                                    sp.baseSize * c.growth * coordScale_,
                                    c.right ? 1.0f : -1.0f, c.phase,
                                    sp.primary, sp.secondary, sp.accent);
      return;
    }

    // Layer 0: Exact 1:1 isotropic Studio Anatomical Renderer (sleek streamlined proportions!)
    const float scale = creatureScale(c);
    const bool turning = std::fabs(reef::fastSin(c.heading)) > 0.16f;
    const float dir = c.right ? 1.0f : -1.0f;
    const bool isTurtle = (sp.shape == BodyShape::SeaTurtle);
    float snoutX = 86.0f, totalLocalX = 192.0f;
    spineLocalSpan(c, snoutX, totalLocalX);

    auto project = [&](float lx, float ly, float wallOffset) -> ecoBio::Pt {
      float ox = 0, oy = 0;
      if (c.isWing3D) {
        // Convention for 3D gliders: wallOffset >= 500 means rigid/explicit Z (no auto wing flap, z = wallOffset - 1000)
        const bool rigidZ = isTurtle || (wallOffset > 400.0f);
        const float lz = (wallOffset > 400.0f) ? (wallOffset - 1000.0f) : wallOffset;
        projectWing3DVertex(c, lx, ly, lz, scale, !rigidZ, ox, oy);
      } else {
        // Apply 3D wall thickness offset along horizontal spine normal + tangent extrapolation past head/tail
        const float uRaw = (snoutX - lx) / totalLocalX;
        const float u = clampf(uRaw, 0.0f, 1.0f);
        const float fIdx = u * (kSpineNodes - 1);
        const int i0 = std::min(kSpineNodes - 2, static_cast<int>(fIdx));
        const float frac = fIdx - i0;
        const float cx = c.spx[i0] + (c.spx[i0 + 1] - c.spx[i0]) * frac;
        const float cy = c.spy[i0] + (c.spy[i0 + 1] - c.spy[i0]) * frac;
        const float cz = c.spz[i0] + (c.spz[i0 + 1] - c.spz[i0]) * frac;
        const int ia = std::max(0, i0 - 1), ib = std::min(kSpineNodes - 1, i0 + 2);
        float tx = c.spx[ia] - c.spx[ib], tz = c.spz[ia] - c.spz[ib];
        const float len = std::hypot(tx, tz);
        if (len > 1e-4f) { tx /= len; tz /= len; } else { tx = 1.0f; tz = 0.0f; }
        const float rx = tz, rz = -tx;
        const float extraDist = (u - uRaw) * (totalLocalX * scale);
        const float swish = (0.4f + 8.5f * u * u) * c.tailAmp * reef::fastSin(c.phase - 4.8f * u) * scale;
        const float taper = (u > 0.04f && u < 0.78f) ? reef::fastSin(((u - 0.04f) / 0.74f) * 3.14159265f) : 0.0f;
        const float lat = swish + wallOffset * taper;
        const float wx = cx + tx * extraDist + rx * lat;
        const float wy = cy + ly * scale + wallOffset * taper * 0.16f;
        const float wz = cz + tz * extraDist + rz * lat;
        const float persp = 240.0f / std::max(95.0f, wz + 240.0f);
        const float half = stride_ * 0.5f;
        ox = half + (wx * coordScale_ - half) * persp;
        oy = half + (wy * coordScale_ - half) * persp;
      }
      return {ox, oy};
    };

    ecoBio::drawAnatomicalFish(bioCanvas, static_cast<int>(sp.shape),
                               sp.primary, sp.secondary, sp.accent,
                               c.phase, c.gillPhase, c.pecPhase, scale,
                               dir, depthFade, turning, project);
  }

#if !defined(AQUARIUM_HOST_SIM)
  void drawCustomVector(uint16_t * /*buf*/, const Creature &c) const {
    if (c.customSlot < 0 || c.customSlot >= kMaxCreatures) return;
    const auto &vf = customVectors[c.customSlot];
    if (vf.strokeCount == 0) return;

    const float scale = 0.23f * c.growth;
    const float qToLocal = vf.coordRange / 127.0f;
    const float depthFade = clampf(1.04f - (c.z + 28.0f) / 180.0f, 0.72f, 1.0f);
    ecoBio::Pt pts[CustomFishStore::kMaxVectorVerts];

    for (uint8_t s = 0; s < vf.strokeCount; ++s) {
      const auto &st = vf.strokes[s];
      const int n = st.ptCount;
      if (n < 2) continue;
      for (int i = 0; i < n; ++i) {
        projectSpineVertex(c, vf.vx[st.ptOffset + i] * qToLocal, vf.vy[st.ptOffset + i] * qToLocal, scale, pts[i].x, pts[i].y);
      }
      const bool closed = (st.styleByte & 0x10u) != 0;
      const bool filled = (st.styleByte & 0x20u) != 0;
      bioCanvas.drawSmoothStroke(pts, n, st.color565, 0.96f * depthFade, closed, filled,
                                 ecoBio::scale565(st.color565, 96u), static_cast<uint32_t>(56.0f * depthFade), true);
    }
  }

  void drawCustomSpriteNative(uint16_t *buf, const Creature &c) const {
    if (c.customSlot < 0 || c.customSlot >= kMaxCreatures) return;
    const auto &sp = customSprites[c.customSlot];
    const int cx = sx(c.x), cy = sy(c.y);
    const int half = CustomFishStore::kSpriteSize / 2;
    const bool flip = !c.right;
    for (int sy_ = 0; sy_ < CustomFishStore::kSpriteSize; ++sy_) {
      for (int sx_ = 0; sx_ < CustomFishStore::kSpriteSize; ++sx_) {
        const uint16_t px = sp.pixels[sy_ * CustomFishStore::kSpriteSize + sx_];
        if (px == 0x0000) continue;
        const int distFromHead = flip ? (CustomFishStore::kSpriteSize - 1 - sx_) : sx_;
        const int waveY = (distFromHead < 10) ? int(reef::fastSin(c.phase + sy_ * 0.25f) * 1.3f) : 0;
        const int dx = flip ? (half - sx_) : (sx_ - half);
        const int tx = cx + dx, ty = cy - half + sy_ + waveY;
        if (static_cast<unsigned>(tx) < static_cast<unsigned>(stride_) &&
            static_cast<unsigned>(ty) < static_cast<unsigned>(stride_)) {
          buf[ty * stride_ + tx] = px;
        }
      }
    }
  }
#endif
};

}  // namespace ecoReef
