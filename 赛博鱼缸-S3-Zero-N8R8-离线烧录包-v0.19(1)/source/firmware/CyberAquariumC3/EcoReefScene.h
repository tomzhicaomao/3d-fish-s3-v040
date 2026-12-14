#pragma once
#include <Adafruit_GFX.h>
#include <Preferences.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "Aquarium.h"
#include "CustomFishStore.h"
#include "FastReefMath.h"

namespace ecoReef {

enum class Layer : uint8_t { MidFish = 0, TopJelly = 1, BottomBenthic = 2 };
enum class BodyShape : uint8_t {
  OvalStriped,   // clownfish, angelfish
  Tang,          // blue tang, yellow tang
  Slender,       // swordtail, neon/gold tetra, guppy
  Puffer,        // pufferfish
  Goldfish,      // flowy tail goldfish
  Lionfish,      // spiky fins
  Moonfish,      // tall disc
  Jelly,         // pulsing bell + tentacles
  Shrimp,        // curved segmented shrimp
  Crab,          // wide shell + claws
  Seahorse       // upright curled tail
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

static constexpr SpeciesSpec SPECIES[] = {
  {"clownfish",      "小丑鱼",     Layer::MidFish,       BodyShape::OvalStriped, 0xFA40, 0xFFFF, 0x0000, 10, 1.00f},
  {"blue_tang",      "蓝吊",       Layer::MidFish,       BodyShape::Tang,        0x1B9F, 0xFFE0, 0x0008, 11, 1.15f},
  {"yellow_tang",    "黄高鳍鱼",   Layer::MidFish,       BodyShape::Tang,        0xFE60, 0xFFE8, 0xA280, 10, 1.08f},
  {"swordtail",      "红箭鱼",     Layer::MidFish,       BodyShape::Slender,     0xF882, 0xFC80, 0xFFFF, 9,  1.22f},
  {"guppy",          "孔雀鱼",     Layer::MidFish,       BodyShape::Slender,     0x4E7F, 0xF818, 0xFFE0, 8,  1.10f},
  {"tetra_gold",     "黄金灯鱼",   Layer::MidFish,       BodyShape::Slender,     0xFE40, 0xFFFF, 0xFA00, 7,  1.25f},
  {"neon_tetra",     "红绿灯鱼",   Layer::MidFish,       BodyShape::Slender,     0x07FF, 0xF800, 0x001F, 7,  1.30f},
  {"angelfish",      "神仙鱼",     Layer::MidFish,       BodyShape::OvalStriped, 0xFFE0, 0x2104, 0xFFFF, 11, 0.85f},
  {"puffer",         "河豚",       Layer::MidFish,       BodyShape::Puffer,      0xFD66, 0xFFF2, 0x4208, 10, 0.78f},
  {"goldfish",       "金鱼",       Layer::MidFish,       BodyShape::Goldfish,    0xFB20, 0xFFE0, 0xFFFF, 10, 0.90f},
  {"lionfish",       "狮子鱼",     Layer::MidFish,       BodyShape::Lionfish,    0xD882, 0xFFF8, 0x4000, 11, 0.72f},
  {"moonfish",       "月光鱼",     Layer::MidFish,       BodyShape::Moonfish,    0xB7FF, 0x5DDF, 0xFFFF, 10, 0.95f},
  {"moon_jelly",     "海月水母",   Layer::TopJelly,      BodyShape::Jelly,       0x7F9F, 0xDFFF, 0xFFFF, 10, 0.55f},
  {"purple_jelly",   "紫荧光水母", Layer::TopJelly,      BodyShape::Jelly,       0xC9BF, 0xF81F, 0x7FFF, 10, 0.52f},
  {"gold_jelly",     "黄金水母",   Layer::TopJelly,      BodyShape::Jelly,       0xFEA0, 0xFFF0, 0xFC00, 9,  0.58f},
  {"cherry_shrimp",  "樱花虾",     Layer::BottomBenthic, BodyShape::Shrimp,      0xF884, 0xFC10, 0x2104, 8,  0.65f},
  {"crystal_shrimp", "水晶虾",     Layer::BottomBenthic, BodyShape::Shrimp,      0xFFFF, 0xF800, 0x0000, 8,  0.62f},
  {"fiddler_crab",   "招潮蟹",     Layer::BottomBenthic, BodyShape::Crab,        0xFB00, 0xFE60, 0x0000, 9,  0.55f},
  {"hermit_crab",    "寄居蟹",     Layer::BottomBenthic, BodyShape::Crab,        0xD4A6, 0xF880, 0x7BEF, 9,  0.48f},
  {"seahorse",       "小海马",     Layer::MidFish,       BodyShape::Seahorse,    0xFD20, 0xFEA0, 0x0000, 9,  0.52f},
};
static constexpr int SPECIES_COUNT = sizeof(SPECIES) / sizeof(SPECIES[0]);

struct Preset {
  const char *id;
  const char *name;
  const char *items;  // comma-separated species IDs (5~6 balanced creatures)
};

static constexpr Preset PRESETS[] = {
  {"coral_classic",  "热带珊瑚礁 (5)",   "clownfish,blue_tang,yellow_tang,moon_jelly,cherry_shrimp"},
  {"deep_jelly",     "深海荧光水母 (4)", "moon_jelly,purple_jelly,gold_jelly,neon_tetra"},
  {"benthic_crab",   "沙底虾蟹微景 (5)", "fiddler_crab,hermit_crab,seahorse,guppy,tetra_gold"},
  {"rainbow_school", "七彩灯鱼群 (6)",   "neon_tetra,tetra_gold,guppy,swordtail,angelfish,crystal_shrimp"},
};
static constexpr int PRESET_COUNT = sizeof(PRESETS) / sizeof(PRESETS[0]);

inline int findSpeciesIndex(const char *id) {
  if (!id) return -1;
  for (int i = 0; i < SPECIES_COUNT; ++i) {
    if (strcmp(SPECIES[i].id, id) == 0) return i;
  }
  return -1;
}

inline uint16_t blend565(uint16_t a, uint16_t b, float t) {
  t = std::max(0.0f, std::min(1.0f, t));
  const int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  const int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  const int r = static_cast<int>(ar + (br - ar) * t);
  const int g = static_cast<int>(ag + (bg - ag) * t);
  const int bl = static_cast<int>(ab + (bb - ab) * t);
  return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

class Scene {
 public:
  static constexpr int kMaxCreatures = 8;
  static constexpr int kMaxFood = 24;
  static constexpr int kMaxBubbles = 28;
  static constexpr int kMaxRain = 16;

  struct Creature {
    bool active = false;
    bool isCustom = false;
    bool isVectorCustom = false;
    int speciesIdx = 0;
    int customSlot = -1;
    Layer layer = Layer::MidFish;
    float x = 108, y = 108, vx = 10, vy = 0;
    float targetX = 108, targetY = 108;
    float phase = 0, turnTime = 2, chew = 0, growth = 1.0f;
    bool right = true;
    bool turning = false;
    float turnElapsed = 0;
    int turnFrom = 1, turnTo = 1;
  };

  struct FoodItem {
    float x = 0, y = 0, vy = 0, age = 0;
    bool sinking = false;  // false=floating fish food, true=sinking shrimp/crab food
    bool active = false;
  };

  struct Bubble {
    float x = 0, y = 0, speed = 10;
    int radius = 1;
    bool fountain = false;
  };

  struct RainDrop {
    float x = 0, y = 0, ripple = 0;
    bool active = false;
  };

  Creature creatures[kMaxCreatures]{};
  FoodItem food[kMaxFood]{};
  Bubble bubbles[kMaxBubbles]{};
  RainDrop rain[kMaxRain]{};
  CustomFishStore::LoadedSprite customSprites[kMaxCreatures]{};
  CustomFishStore::LoadedVector customVectors[kMaxCreatures]{};
  String activeSpecList = PRESETS[0].items;
  float time = 0;
  float fountainUntil = 0;
  uint32_t meals = 0;
  uint32_t lastMealTimeMs = 0;

  void begin(Preferences &prefs, CustomFishStore &store) {
    rng_ = esp_random() ? esp_random() : 12345;
    for (int i = 0; i < kMaxBubbles; ++i) {
      bubbles[i] = {rnd(12, 204), rnd(18, 204), rnd(8, 17), (i % 3 == 0) ? 2 : 1, false};
    }
    const String saved = prefs.getString("eco_list", PRESETS[0].items);
    applyRoster(saved, store, nullptr);
  }

  /**
   * Parses comma-separated entries: built-in IDs or "custom:<id>".
   * Enforces aesthetic limits: max 8 total, max 2 TopJelly, max 2 BottomBenthic.
   */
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
      c.turnTime = rnd(1.0f, 3.5f);
      c.right = (total % 2 == 0);

      if (token.startsWith("custom:")) {
        const String cid = token.substring(7);
        if (store.loadVector(cid, customVectors[total])) {
          c.isCustom = true;
          c.isVectorCustom = true;
          c.customSlot = total;
          c.layer = static_cast<Layer>(customVectors[total].layer);
        } else if (store.load(cid, customSprites[total])) {
          c.isCustom = true;
          c.isVectorCustom = false;
          c.customSlot = total;
          c.layer = static_cast<Layer>(customSprites[total].layer);
        } else {
          continue;
        }
      } else {
        const int idx = findSpeciesIndex(token.c_str());
        if (idx < 0) continue;
        c.speciesIdx = idx;
        c.layer = SPECIES[idx].layer;
      }

      if (c.layer == Layer::TopJelly) {
        if (jellies >= 2) continue;
        ++jellies;
        c.x = rnd(36, 180); c.y = rnd(30, 82);
        c.targetX = rnd(36, 180); c.targetY = rnd(30, 82);
      } else if (c.layer == Layer::BottomBenthic) {
        if (benthic >= 2) continue;
        ++benthic;
        c.x = rnd(32, 184); c.y = rnd(182, 194);
        c.targetX = rnd(32, 184); c.targetY = c.y;
      } else {
        c.x = rnd(30, 186); c.y = rnd(48, 162);
        c.targetX = rnd(30, 186); c.targetY = rnd(46, 164);
      }
      c.vx = c.right ? 12.0f : -12.0f;
      creatures[total++] = c;
      if (!accepted.isEmpty()) accepted += ',';
      accepted += token;
    }

    if (total == 0) {
      // Fallback to first preset
      activeSpecList = PRESETS[0].items;
      if (&csv != &activeSpecList) applyRoster(activeSpecList, store, prefs);
      return;
    }
    activeSpecList = accepted;
    if (prefs) prefs->putString("eco_list", activeSpecList);
  }

  int activeCount() const {
    int n = 0;
    for (const auto &c : creatures) if (c.active) ++n;
    return n;
  }

  int activeFoodCount() const {
    int n = 0;
    for (const auto &f : food) if (f.active) ++n;
    return n;
  }

  int feed(bool sinking) {
    int added = 0;
    for (int i = 0; i < kMaxFood && added < 4; ++i) {
      if (!food[i].active) {
        food[i] = {rnd(36, 180), sinking ? rnd(26, 40) : rnd(20, 30),
                   sinking ? 26.0f : 6.0f, 0.0f, sinking, true};
        ++added;
      }
    }
    return added;
  }

  void triggerFountain() {
    fountainUntil = time + 4.5f;
  }

  void update(float dt, bool isRaining) {
    time += dt;
    const bool hungry = (millis() - lastMealTimeMs > 90000);

    // Update food
    for (auto &f : food) {
      if (!f.active) continue;
      f.age += dt;
      if (f.sinking) {
        f.y = std::min(194.0f, f.y + f.vy * dt);
      } else {
        f.y = std::min(168.0f, f.y + f.vy * dt);
        f.x += std::sin(time * 2.5f + f.age) * 3.0f * dt;
      }
      if (f.age > 24.0f) f.active = false;
    }

    // Update bubbles
    const bool fountain = time < fountainUntil;
    for (int i = 0; i < kMaxBubbles; ++i) {
      auto &b = bubbles[i];
      const bool activeB = (i < 12) || fountain;
      if (!activeB) continue;
      const float spd = fountain ? b.speed * 2.4f : b.speed;
      b.y -= spd * dt;
      b.x += std::sin(time * 3.0f + i) * 4.0f * dt;
      if (b.y < 18.0f) {
        b.y = 198.0f;
        b.x = fountain ? rnd(86, 130) : rnd(14, 202);
      }
    }

    // Update rain ripples
    for (auto &r : rain) {
      if (isRaining && !r.active && rnd(0, 100) < 12) {
        r = {rnd(18, 198), rnd(4, 18), 0.1f, true};
      }
      if (!r.active) continue;
      if (r.y < 20.0f) {
        r.y += 45.0f * dt;
      } else {
        r.ripple += 16.0f * dt;
        if (r.ripple > 11.0f) r.active = false;
      }
    }

    // Update creatures
    for (auto &c : creatures) {
      if (!c.active) continue;
      c.phase += dt * 4.2f;
      if (c.chew > 0) c.chew = std::max(0.0f, c.chew - dt);
      c.turnTime -= dt;

      const float baseSpd = c.isCustom ? 22.0f : SPECIES[c.speciesIdx].speed * 24.0f;

      // Look for nearest matching food
      int bestFood = -1;
      float bestDist = 1e9f;
      for (int fi = 0; fi < kMaxFood; ++fi) {
        if (!food[fi].active) continue;
        if (c.layer == Layer::BottomBenthic && !food[fi].sinking) continue;
        if (c.layer != Layer::BottomBenthic && food[fi].sinking && food[fi].y > 165.0f) continue;
        const float dx = food[fi].x - c.x;
        const float dy = food[fi].y - c.y;
        const float d = dx * dx + dy * dy;
        if (d < bestDist) { bestDist = d; bestFood = fi; }
      }

      if (bestFood >= 0) {
        c.targetX = food[bestFood].x;
        c.targetY = (c.layer == Layer::BottomBenthic) ? c.y : food[bestFood].y;
        if (bestDist < 100.0f) {
          food[bestFood].active = false;
          c.chew = 0.7f;
          c.growth = std::min(1.25f, c.growth + 0.025f);
          ++meals;
          lastMealTimeMs = millis();
        }
      } else if (c.turnTime <= 0) {
        c.turnTime = rnd(1.8f, 4.5f);
        if (c.layer == Layer::BottomBenthic) {
          c.targetX = rnd(28, 188);
          c.targetY = rnd(183, 194);
        } else if (c.layer == Layer::TopJelly) {
          c.targetX = rnd(32, 184);
          c.targetY = rnd(28, 86);
        } else {
          c.targetX = rnd(28, 188);
          c.targetY = hungry ? rnd(28, 65) : rnd(44, 166);
        }
      }

      const float dx = c.targetX - c.x;
      const float dy = c.targetY - c.y;
      const float dist = std::sqrt(dx * dx + dy * dy);
      if (dist > 2.0f) {
        const float mult = (bestFood >= 0) ? 1.55f : 1.0f;
        const float tvx = (dx / dist) * baseSpd * mult;
        const float tvy = (dy / dist) * baseSpd * mult;
        c.vx += (tvx - c.vx) * std::min(1.0f, dt * 3.0f);
        c.vy += (tvy - c.vy) * std::min(1.0f, dt * 3.0f);
      }

      if (c.layer == Layer::TopJelly) {
        // Pulsing motion
        const float pulse = 0.55f + 0.45f * std::sin(c.phase * 0.7f);
        c.x += c.vx * dt * 0.7f;
        c.y += c.vy * dt * pulse + std::sin(c.phase * 0.7f) * 4.0f * dt;
      } else if (c.layer == Layer::BottomBenthic) {
        c.x += c.vx * dt;
        c.y = std::max(182.0f, std::min(195.0f, c.y + c.vy * dt * 0.4f));
      } else {
        c.x += c.vx * dt;
        c.y += c.vy * dt;
      }

      c.x = std::max(22.0f, std::min(194.0f, c.x));
      if (c.layer == Layer::TopJelly) c.y = std::max(26.0f, std::min(96.0f, c.y));
      else if (c.layer == Layer::MidFish) c.y = std::max(28.0f, std::min(172.0f, c.y));
      if (std::fabs(c.vx) > 1.2f) {
        const bool nextRight = c.vx >= 0;
        if (c.isVectorCustom && nextRight != c.right && !c.turning) {
          c.turning = true;
          c.turnElapsed = 0.0f;
          c.turnFrom = c.right ? 1 : -1;
          c.turnTo = nextRight ? 1 : -1;
        }
        c.right = nextRight;
      }
      if (c.turning) {
        c.turnElapsed += dt;
        if (c.turnElapsed >= 0.48f) {
          c.turning = false;
          c.turnElapsed = 0.0f;
        }
      }
    }
  }

  void render(GFXcanvas16 &canvas, float dayPhase, bool showClock, int clkH, int clkM, bool clkOk) {
    const int W = Aquarium::kSize;
    // Day/night water palette: 0=dawn, 1=day, 2=dusk, 3=night
    uint16_t topC = 0x026B, botC = 0x00C4;
    if (dayPhase < 1.0f) {
      topC = blend565(0x0126, 0x2412, dayPhase);
      botC = blend565(0x0063, 0x0148, dayPhase);
    } else if (dayPhase < 2.0f) {
      topC = blend565(0x2412, 0x0351, dayPhase - 1.0f);
      botC = blend565(0x0148, 0x0107, dayPhase - 1.0f);
    } else if (dayPhase < 3.0f) {
      topC = blend565(0x0351, 0x418B, dayPhase - 2.0f);
      botC = blend565(0x0107, 0x1085, dayPhase - 2.0f);
    } else {
      topC = blend565(0x418B, 0x00A4, dayPhase - 3.0f);
      botC = blend565(0x1085, 0x0022, dayPhase - 3.0f);
    }
    const bool nightGlow = (dayPhase >= 2.7f || dayPhase < 0.3f);

    for (int y = 0; y < W; ++y) {
      const float t = static_cast<float>(y) / (W - 1);
      uint16_t rowC = blend565(topC, botC, t);
      if (y < 20) rowC = blend565(0x0000, topC, y / 20.0f);
      canvas.drawFastHLine(0, y, W, rowC);
    }

    // Subtle surface shimmer & rain ripples
    const uint16_t surfC = nightGlow ? 0x1B94 : 0x5E7D;
    for (int x = 8; x < W - 8; x += 6) {
      const int sy = 19 + static_cast<int>(std::sin(time * 2.2f + x * 0.08f) * 1.5f);
      canvas.drawPixel(x, sy, surfC);
    }
    for (const auto &r : rain) {
      if (!r.active) continue;
      if (r.y < 20.0f) {
        canvas.drawFastVLine(static_cast<int>(r.x), static_cast<int>(r.y), 3, 0x9F3F);
      } else {
        const int rx = static_cast<int>(r.x), rr = static_cast<int>(r.ripple);
        canvas.drawFastHLine(rx - rr, 20, rr * 2, blend565(0x9F3F, topC, r.ripple / 11.0f));
      }
    }

    // Sandy floor & swaying seagrass/corals
    const uint16_t sandC = nightGlow ? 0x2943 : 0x6B08;
    canvas.fillRect(0, 195, W, 21, sandC);
    canvas.drawFastHLine(0, 195, W, nightGlow ? 0x39C5 : 0x9C6C);
    drawEnvironment(canvas, nightGlow);

    // Bubbles
    for (int i = 0; i < kMaxBubbles; ++i) {
      if (i >= 12 && time >= fountainUntil) break;
      const auto &b = bubbles[i];
      canvas.drawCircle(static_cast<int>(b.x), static_cast<int>(b.y), b.radius, 0x7F5F);
    }

    // Food
    for (const auto &f : food) {
      if (!f.active) continue;
      const uint16_t fc = f.sinking ? 0xA380 : 0xFE60;
      canvas.fillCircle(static_cast<int>(f.x), static_cast<int>(f.y), 2, fc);
    }

    // Creatures
    for (const auto &c : creatures) {
      if (!c.active) continue;
      if (c.isCustom) {
        if (c.isVectorCustom) drawCustomVector(canvas, c);
        else drawCustomSprite(canvas, c);
      } else {
        drawBuiltinCreature(canvas, c, nightGlow);
      }
    }

    // Minimalist corner clock
    if (showClock && clkOk) {
      char buf[8];
      snprintf(buf, sizeof(buf), "%02d:%02d", clkH, clkM);
      canvas.setTextSize(1);
      canvas.setTextColor(nightGlow ? 0x6DFC : 0xCE79);
      canvas.setCursor(W - 34, 4);
      canvas.print(buf);
    }
  }

 private:
  uint32_t rng_ = 12345;
  float rnd(float lo, float hi) {
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
    return lo + (rng_ / 4294967295.0f) * (hi - lo);
  }

  void drawEnvironment(GFXcanvas16 &canvas, bool nightGlow) {
    const uint16_t weedA = nightGlow ? 0x0B89 : 0x1D86;
    const uint16_t weedB = nightGlow ? 0x0E73 : 0x2EA9;
    static constexpr int roots[] = {24, 34, 62, 154, 184, 194};
    for (int idx = 0; idx < 6; ++idx) {
      const int rx = roots[idx];
      const int h = 24 + (idx % 3) * 10;
      for (int dy = 0; dy < h; dy += 2) {
        const float sway = std::sin(time * 1.8f + idx + dy * 0.12f) * (dy * 0.12f);
        canvas.fillCircle(rx + static_cast<int>(sway), 195 - dy, 1, (idx & 1) ? weedA : weedB);
      }
    }
    // Small coral accents
    canvas.fillCircle(104, 193, 5, nightGlow ? 0x9018 : 0xF9A6);
    canvas.fillCircle(112, 194, 4, nightGlow ? 0x7014 : 0xFB4A);
  }

  static inline uint16_t add565(uint16_t dst, uint16_t src) {
    uint32_t r = ((dst >> 11) & 31u) + ((src >> 11) & 31u);
    uint32_t g = ((dst >> 5) & 63u) + ((src >> 5) & 63u);
    uint32_t b = (dst & 31u) + (src & 31u);
    if (r > 31u) r = 31u;
    if (g > 63u) g = 63u;
    if (b > 31u) b = 31u;
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
  }

  static inline uint16_t blend25Swar(uint16_t dst, uint16_t src) {
    const uint16_t d75 = dst - ((dst >> 2) & 0x39E7u);
    const uint16_t s25 = (src >> 2) & 0x39E7u;
    return static_cast<uint16_t>(d75 + s25);
  }

  static inline void putAddPx(uint16_t *buf, int x, int y, uint16_t col) {
    constexpr int W = Aquarium::kSize;
    if (static_cast<unsigned>(x) >= W || static_cast<unsigned>(y) >= W) return;
    buf[y * W + x] = add565(buf[y * W + x], col);
  }

  static void drawNeonSeg(uint16_t *buf, int x0, int y0, int x1, int y1, uint16_t outerC, uint16_t coreC) {
    int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    const bool horiz = dx >= -dy;
    while (true) {
      putAddPx(buf, x0, y0, coreC);
      if (horiz) {
        putAddPx(buf, x0, y0 - 1, outerC);
        putAddPx(buf, x0, y0 + 1, outerC);
      } else {
        putAddPx(buf, x0 - 1, y0, outerC);
        putAddPx(buf, x0 + 1, y0, outerC);
      }
      if (x0 == x1 && y0 == y1) break;
      const int e2 = err << 1;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }

  void drawCustomVector(GFXcanvas16 &canvas, const Creature &c) {
    if (c.customSlot < 0 || c.customSlot >= kMaxCreatures) return;
    const auto &vf = customVectors[c.customSlot];
    if (vf.strokeCount == 0) return;

    uint16_t *buf = canvas.getBuffer();
    if (!buf) return;

    constexpr int W = Aquarium::kSize;
    const float u = c.turning ? std::max(0.0f, std::min(1.0f, c.turnElapsed / 0.48f)) : 0.0f;
    const float easeU = u * u * (3.0f - 2.0f * u);
    const float headYaw = c.turning ? 3.14159265f * easeU : 0.0f;
    const float sinHead = reef::fastSin(headYaw);
    const int dir = c.turning ? c.turnFrom : (c.right ? 1 : -1);
    const float scale = 0.21f * c.growth;
    const float qToLocal = vf.coordRange / 127.0f;

    float px[CustomFishStore::kMaxVectorVerts];
    float py[CustomFishStore::kMaxVectorVerts];
    int cuts[48];

    for (uint8_t s = 0; s < vf.strokeCount; ++s) {
      const auto &st = vf.strokes[s];
      const int n = st.ptCount;
      if (n < 2) continue;

      for (int i = 0; i < n; ++i) {
        const float lx = vf.vx[st.ptOffset + i] * qToLocal;
        const float ly = vf.vy[st.ptOffset + i] * qToLocal;
        const float rear = std::max(0.0f, std::min(1.0f, (86.0f - lx) / 178.0f));
        const float bend = (0.35f + 8.6f * rear * rear) * reef::fastSin(c.phase - 5.1f * rear);
        const float qy = ly + bend;
        const float localYaw = c.turning
            ? std::max(0.0f, std::min(3.14159265f, headYaw - rear * 0.72f * sinHead))
            : 0.0f;
        const float cosY = reef::fastCos(localYaw);
        const float sinY = reef::fastSin(localYaw);
        const float rawX = lx * scale * dir;
        const float persp = 240.0f / std::max(110.0f, 240.0f - rawX * sinY * 0.8f);
        px[i] = c.x + rawX * cosY * persp;
        py[i] = c.y + qy * scale * persp;
      }

      const bool closed = (st.styleByte & 0x10u) != 0;
      const bool filled = (st.styleByte & 0x20u) != 0;

      // Full-line SWAR 25% alpha fill (zero LUT overhead, no interlace banding)
      if (filled && n >= 3) {
        int minY = W, maxY = 0;
        for (int i = 0; i < n; ++i) {
          const int iy = static_cast<int>(py[i]);
          if (iy < minY) minY = iy;
          if (iy > maxY) maxY = iy;
        }
        minY = std::max(0, minY);
        maxY = std::min(W - 1, maxY);
        for (int y = minY; y <= maxY; ++y) {
          const float fy = static_cast<float>(y) + 0.5f;
          int cnt = 0;
          for (int i = 0, j = n - 1; i < n; j = i++) {
            if ((py[j] > fy) != (py[i] > fy)) {
              if (cnt < 48) {
                cuts[cnt++] = static_cast<int>(px[j] + (fy - py[j]) * (px[i] - px[j]) / (py[i] - py[j]));
              }
            }
          }
          std::sort(cuts, cuts + cnt);
          uint16_t *row = buf + y * W;
          for (int i = 0; i + 1 < cnt; i += 2) {
            const int x0 = std::max(0, cuts[i]);
            const int x1 = std::min(W - 1, cuts[i + 1]);
            for (int x = x0; x <= x1; ++x) {
              row[x] = blend25Swar(row[x], st.color565);
            }
          }
        }
      }

      // Dual-layer neon Bresenham (outer 25% dim halo + inner bright core, saturating add)
      const uint16_t outerC = (st.color565 >> 2) & 0x39E7u;
      for (int i = 1; i < n; ++i) {
        drawNeonSeg(buf, static_cast<int>(px[i - 1]), static_cast<int>(py[i - 1]),
                    static_cast<int>(px[i]), static_cast<int>(py[i]), outerC, st.color565);
      }
      if (closed && n >= 3) {
        drawNeonSeg(buf, static_cast<int>(px[n - 1]), static_cast<int>(py[n - 1]),
                    static_cast<int>(px[0]), static_cast<int>(py[0]), outerC, st.color565);
      }
    }
  }

  void drawCustomSprite(GFXcanvas16 &canvas, const Creature &c) {
    if (c.customSlot < 0 || c.customSlot >= kMaxCreatures) return;
    const auto &sp = customSprites[c.customSlot];
    const int cx = static_cast<int>(c.x);
    const int cy = static_cast<int>(c.y);
    const int half = CustomFishStore::kSpriteSize / 2;
    const bool flip = !c.right;
    for (int sy = 0; sy < CustomFishStore::kSpriteSize; ++sy) {
      for (int sx = 0; sx < CustomFishStore::kSpriteSize; ++sx) {
        const uint16_t px = sp.pixels[sy * CustomFishStore::kSpriteSize + sx];
        if (px == 0x0000) continue;
        // Subtle tail wave near trailing edge
        const int distFromHead = flip ? (CustomFishStore::kSpriteSize - 1 - sx) : sx;
        const int waveY = (distFromHead < 10) ? static_cast<int>(std::sin(c.phase + sy * 0.25f) * 1.3f) : 0;
        const int dx = flip ? (half - sx) : (sx - half);
        canvas.drawPixel(cx + dx, cy - half + sy + waveY, px);
      }
    }
  }

  void drawBuiltinCreature(GFXcanvas16 &canvas, const Creature &c, bool nightGlow) {
    const auto &sp = SPECIES[c.speciesIdx];
    const int cx = static_cast<int>(c.x);
    const int cy = static_cast<int>(c.y);
    const int dir = c.right ? 1 : -1;
    const int s = static_cast<int>(sp.baseSize * c.growth);
    const float wag = std::sin(c.phase);

    switch (sp.shape) {
      case BodyShape::Jelly: {
        const float pulse = std::sin(c.phase * 0.7f);
        const int bw = s + static_cast<int>(pulse * 2.0f);
        const int bh = std::max(5, s - 2 - static_cast<int>(pulse * 1.5f));
        const uint16_t bellC = nightGlow ? sp.secondary : sp.primary;
        for (int dy = -bh; dy <= 0; ++dy) {
          const float r = std::sqrt(std::max(0.0f, 1.0f - (dy * dy) / static_cast<float>(bh * bh)));
          const int hw = static_cast<int>(bw * r);
          canvas.drawFastHLine(cx - hw, cy + dy, hw * 2 + 1, (dy < -bh / 2) ? sp.accent : bellC);
        }
        for (int t = -2; t <= 2; ++t) {
          const int tx = cx + t * (bw / 3);
          for (int k = 1; k <= s + 4; k += 2) {
            const int ox = static_cast<int>(std::sin(c.phase + k * 0.35f + t) * 2.2f);
            canvas.drawPixel(tx + ox, cy + k, sp.secondary);
          }
        }
        break;
      }
      case BodyShape::Crab: {
        const int w = s;
        const int h = std::max(4, s / 2 + 1);
        canvas.fillRoundRect(cx - w, cy - h, w * 2, h * 2, 3, sp.primary);
        canvas.fillCircle(cx - w + 2, cy - h - 1, 2, sp.secondary);
        canvas.fillCircle(cx + w - 2, cy - h - 1, 2, sp.secondary);
        canvas.drawPixel(cx - w + 2, cy - h - 1, 0x0000);
        canvas.drawPixel(cx + w - 2, cy - h - 1, 0x0000);
        // Waving claws + legs
        const int clawLift = static_cast<int>(std::fabs(wag) * 3.0f);
        canvas.fillCircle(cx + dir * (w + 2), cy - 2 - clawLift, 2, sp.secondary);
        for (int l = -1; l <= 1; ++l) {
          canvas.drawLine(cx + l * 3, cy + h - 1, cx + l * 4 + static_cast<int>(wag * 2), cy + h + 3, sp.primary);
        }
        break;
      }
      case BodyShape::Shrimp: {
        const int len = s + 2;
        for (int i = 0; i < 4; ++i) {
          const int sx = cx - dir * (i * 3 - 3);
          const int sy = cy + (i > 1 ? 1 : 0);
          canvas.fillCircle(sx, sy, 2, (i & 1) ? sp.secondary : sp.primary);
        }
        // Long antennae
        canvas.drawLine(cx + dir * 5, cy - 1, cx + dir * (len + 3), cy - 4 + static_cast<int>(wag * 2), sp.secondary);
        canvas.drawPixel(cx + dir * 4, cy - 1, sp.accent);
        break;
      }
      case BodyShape::Seahorse: {
        canvas.fillCircle(cx + dir * 2, cy - s / 2, 3, sp.primary);
        canvas.drawFastHLine(cx + dir * 2, cy - s / 2, dir * 5, sp.primary);
        canvas.fillRoundRect(cx - 2, cy - s / 3, 5, s, 2, sp.secondary);
        canvas.drawCircle(cx - dir * 2, cy + s / 2 + 1, 2, sp.primary);
        canvas.drawPixel(cx + dir * 3, cy - s / 2 - 1, sp.accent);
        break;
      }
      default: {
        // Generic parameterized fish renderer for 12 fish species
        const int rx = (sp.shape == BodyShape::Slender) ? s + 3 : s;
        const int ry = (sp.shape == BodyShape::Moonfish || sp.shape == BodyShape::OvalStriped) ? s - 1
                       : (sp.shape == BodyShape::Slender ? std::max(3, s / 2) : s - 2);
        const int tailWag = static_cast<int>(wag * 3.0f);
        // Tail
        const int tx = cx - dir * rx;
        const int tailSpan = (sp.shape == BodyShape::Goldfish) ? ry + 3 : ry;
        canvas.fillTriangle(tx, cy, tx - dir * (s / 2 + 3), cy - tailSpan + tailWag,
                            tx - dir * (s / 2 + 3), cy + tailSpan + tailWag, sp.secondary);
        // Body
        for (int dx = -rx; dx <= rx; ++dx) {
          const float nr = std::sqrt(std::max(0.0f, 1.0f - (dx * dx) / static_cast<float>(rx * rx)));
          const int hh = std::max(1, static_cast<int>(ry * nr));
          uint16_t col = sp.primary;
          if (sp.shape == BodyShape::OvalStriped && (std::abs(dx) == 2 || std::abs(dx - dir * 4) <= 1)) {
            col = sp.secondary;
          } else if (sp.shape == BodyShape::Lionfish && ((dx + rx) % 3 == 0)) {
            col = sp.secondary;
          }
          canvas.drawFastVLine(cx + dx, cy - hh, hh * 2 + 1, col);
        }
        if (sp.shape == BodyShape::Slender) {
          canvas.drawFastHLine(cx - rx + 2, cy, rx * 2 - 4, sp.secondary);
        }
        if (sp.shape == BodyShape::Puffer && c.chew > 0) {
          canvas.drawCircle(cx, cy, ry + 2, sp.secondary);
        }
        // Eye
        const int ex = cx + dir * (rx - 3);
        canvas.fillCircle(ex, cy - std::max(1, ry / 3), 2, 0xFFFF);
        canvas.drawPixel(ex + dir, cy - std::max(1, ry / 3), 0x0000);
        break;
      }
    }
  }
};

}  // namespace ecoReef
