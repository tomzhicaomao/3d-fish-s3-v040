#pragma once
#include <Adafruit_GFX.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "Aquarium.h"

namespace holidayTree {

/**
 * Holographic 3D spiral particle Christmas tree + physics fireworks on pure black background
 * for 45-degree Pepper's ghost prism displays.
 */
class Scene {
 public:
  static constexpr int kTreeParticles = 210;
  static constexpr int kSnowCount = 24;
  static constexpr int kMaxFireworks = 5;
  static constexpr int kSparksPerFw = 26;

  struct TreePt {
    float yNorm;    // 0 = top, 1 = bottom
    float angle;
    float radius;
    uint8_t kind;   // 0=spiral ribbon, 1=body sparkle, 2=ornament
  };

  struct Spark {
    float x, y, vx, vy, life, maxLife;
    uint16_t color;
    bool active;
  };

  struct Firework {
    bool active = false;
    bool exploded = false;
    float rx = 0, ry = 0, rvy = 0, targetY = 0;
    uint16_t color = 0xFFFF;
    Spark sparks[kSparksPerFw]{};
  };

  struct Snow {
    float x, y, vy, drift;
  };

  TreePt treePts[kTreeParticles]{};
  Firework fireworks[kMaxFireworks]{};
  Snow snow[kSnowCount]{};
  uint8_t theme = 0;  // 0=ice-cyan, 1=classic-gold, 2=cyber-pink
  float time = 0;
  float nextAutoFw = 0.8f;

  void begin(uint8_t savedTheme = 0) {
    theme = savedTheme <= 2 ? savedTheme : 0;
    rng_ = esp_random() ? esp_random() : 54321;
    for (int i = 0; i < kTreeParticles; ++i) {
      const float u = static_cast<float>(i) / (kTreeParticles - 1);
      if (i < 90) {
        // Primary & secondary spiral ribbons
        const float t = static_cast<float>(i % 45) / 44.0f;
        const float arm = (i < 45) ? 0.0f : 3.14159f;
        treePts[i] = {t, t * 18.0f + arm, 6.0f + t * 50.0f, 0};
      } else {
        // Pine body sparkles & ornaments
        const float y = std::sqrt(u);
        treePts[i] = {y, rnd(0, 6.283f), rnd(0.25f, 1.0f) * (5.0f + y * 48.0f),
                      static_cast<uint8_t>((i % 9 == 0) ? 2 : 1)};
      }
    }
    for (int i = 0; i < kSnowCount; ++i) {
      snow[i] = {rnd(6, Aquarium::kSize - 6), rnd(4, Aquarium::kSize - 4), rnd(8, 22), rnd(0, 6.28f)};
    }
  }

  void launchFirework(bool centerBias = false) {
    for (auto &fw : fireworks) {
      if (!fw.active) {
        fw.active = true;
        fw.exploded = false;
        fw.rx = centerBias ? rnd(40, 176) : (rnd(0, 1) > 0.5f ? rnd(22, 74) : rnd(142, 194));
        fw.ry = 196.0f;
        fw.rvy = -rnd(130.0f, 165.0f);
        fw.targetY = rnd(26.0f, 96.0f);
        fw.color = pickFwColor();
        for (auto &sp : fw.sparks) sp.active = false;
        return;
      }
    }
  }

  void update(float dt) {
    time += dt;
    nextAutoFw -= dt;
    if (nextAutoFw <= 0) {
      launchFirework(false);
      nextAutoFw = rnd(1.0f, 2.3f);
    }

    for (auto &s : snow) {
      s.y += s.vy * dt;
      s.x += std::sin(time * 1.4f + s.drift) * 7.0f * dt;
      if (s.y > Aquarium::kSize - 6) {
        s.y = 4;
        s.x = rnd(6, Aquarium::kSize - 6);
      }
    }

    for (auto &fw : fireworks) {
      if (!fw.active) continue;
      if (!fw.exploded) {
        fw.ry += fw.rvy * dt;
        fw.rvy += 45.0f * dt;
        if (fw.ry <= fw.targetY || fw.rvy >= -10.0f) {
          fw.exploded = true;
          for (int i = 0; i < kSparksPerFw; ++i) {
            const float ang = (6.28318f * i) / kSparksPerFw + rnd(-0.12f, 0.12f);
            const float spd = rnd(24.0f, 72.0f);
            fw.sparks[i] = {fw.rx, fw.ry, std::cos(ang) * spd, std::sin(ang) * spd,
                            0.0f, rnd(0.8f, 1.5f), fw.color, true};
          }
        }
      } else {
        bool anyAlive = false;
        for (auto &sp : fw.sparks) {
          if (!sp.active) continue;
          sp.life += dt;
          if (sp.life >= sp.maxLife) { sp.active = false; continue; }
          anyAlive = true;
          sp.vx *= (1.0f - 1.4f * dt);
          sp.vy = sp.vy * (1.0f - 1.4f * dt) + 38.0f * dt;  // gravity
          sp.x += sp.vx * dt;
          sp.y += sp.vy * dt;
        }
        if (!anyAlive) fw.active = false;
      }
    }
  }

  void render(GFXcanvas16 &canvas) {
    const int W = Aquarium::kSize;
    canvas.fillScreen(0x0000);  // Pure black for 45-degree Pepper's ghost prism

    // Theme palettes: {ribbon, body, ornament, glowRing}
    static constexpr uint16_t THEMES[3][4] = {
      {0xEFFF, 0x37FF, 0xFFE0, 0x055A},  // 0: Ice Cyan (matches reference video)
      {0xFEA0, 0x2F68, 0xF800, 0x8320},  // 1: Classic Gold & Pine
      {0xF9FF, 0x83FF, 0x07FF, 0x6014},  // 2: Cyber Neon
    };
    const uint16_t *pal = THEMES[theme <= 2 ? theme : 0];

    // Gentle snow
    for (const auto &s : snow) {
      canvas.drawPixel(static_cast<int>(s.x), static_cast<int>(s.y), 0x7BEF);
    }

    // Fireworks (behind/around tree)
    for (const auto &fw : fireworks) {
      if (!fw.active) continue;
      if (!fw.exploded) {
        const int x = static_cast<int>(fw.rx), y = static_cast<int>(fw.ry);
        canvas.drawLine(x, y, x, std::min(W - 1, y + 7), fw.color);
        canvas.fillCircle(x, y, 1, 0xFFFF);
      } else {
        for (const auto &sp : fw.sparks) {
          if (!sp.active) continue;
          const float frac = 1.0f - (sp.life / sp.maxLife);
          if (frac < 0.25f && (static_cast<int>(time * 24) & 1)) continue;  // twinkle fade
          const uint16_t c = scale565(sp.color, frac);
          const int sx = static_cast<int>(sp.x), sy = static_cast<int>(sp.y);
          canvas.drawPixel(sx, sy, c);
          if (frac > 0.45f) {
            canvas.drawPixel(sx - static_cast<int>(sp.vx * 0.03f),
                             sy - static_cast<int>(sp.vy * 0.03f), scale565(c, 0.55f));
          }
        }
      }
    }

    // Base swirling holographic rings
    const int cx = W / 2;
    const int baseY = 186;
    for (int i = 0; i < 42; ++i) {
      const float a = (6.28318f * i) / 42.0f + time * 1.1f;
      const float rx = 56.0f + std::sin(a * 3.0f + time) * 3.0f;
      const int px = cx + static_cast<int>(std::cos(a) * rx);
      const int py = baseY + static_cast<int>(std::sin(a) * 11.0f);
      const float depth = 0.45f + 0.55f * (std::sin(a) * 0.5f + 0.5f);
      canvas.drawPixel(px, py, scale565(pal[3], depth));
    }

    // 3D rotating particle Christmas tree
    const int topY = 44;
    const int treeH = 140;
    const float spin = time * 1.15f;
    for (int i = 0; i < kTreeParticles; ++i) {
      const auto &p = treePts[i];
      const float a = p.angle + spin;
      const float cosA = std::cos(a);
      const float sinA = std::sin(a);
      const float persp = 1.0f + sinA * 0.16f;
      const int px = cx + static_cast<int>(cosA * p.radius * persp);
      const int py = topY + static_cast<int>(p.yNorm * treeH + sinA * p.radius * 0.14f);
      const float depth = 0.35f + 0.65f * (sinA * 0.5f + 0.5f);

      if (p.kind == 0) {
        const uint16_t c = scale565(pal[0], depth);
        canvas.drawPixel(px, py, c);
        if (depth > 0.72f) canvas.drawPixel(px + 1, py, scale565(c, 0.6f));
      } else if (p.kind == 2) {
        const float pulse = 0.6f + 0.4f * std::sin(time * 5.0f + i);
        canvas.fillCircle(px, py, depth > 0.75f ? 1 : 0, scale565(pal[2], depth * pulse));
      } else {
        const float twinkle = ((i + static_cast<int>(time * 8)) % 7 == 0) ? 1.0f : 0.65f;
        canvas.drawPixel(px, py, scale565(pal[1], depth * twinkle));
      }
    }

    // Glowing star topper
    const float starPulse = 0.75f + 0.25f * std::sin(time * 4.5f);
    const uint16_t starC = scale565(0xFFE0, starPulse);
    const int sy = topY - 6;
    canvas.drawFastHLine(cx - 7, sy, 15, scale565(0xFFFF, starPulse));
    canvas.drawFastVLine(cx, sy - 7, 15, scale565(0xFFFF, starPulse));
    canvas.drawLine(cx - 4, sy - 4, cx + 4, sy + 4, starC);
    canvas.drawLine(cx - 4, sy + 4, cx + 4, sy - 4, starC);
    canvas.fillCircle(cx, sy, 2, 0xFFFF);
  }

 private:
  uint32_t rng_ = 54321;
  float rnd(float lo, float hi) {
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
    return lo + (rng_ / 4294967295.0f) * (hi - lo);
  }

  uint16_t pickFwColor() {
    static constexpr uint16_t FW_COLORS[] = {0x07FF, 0xFFFF, 0xFFE0, 0xF81F, 0x5DDF, 0xFD20};
    return FW_COLORS[static_cast<int>(rnd(0, 5.99f))];
  }

  static uint16_t scale565(uint16_t c, float s) {
    s = std::max(0.0f, std::min(1.0f, s));
    const int r = static_cast<int>(((c >> 11) & 31) * s);
    const int g = static_cast<int>(((c >> 5) & 63) * s);
    const int b = static_cast<int>((c & 31) * s);
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
  }
};

}  // namespace holidayTree
