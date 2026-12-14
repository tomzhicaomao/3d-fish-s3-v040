#pragma once
// 1:1 Port of studio/engine/holiday-tree.js:
// Exquisite jewelry-grade holographic 3D Christmas tree + multi-style silk-trail fireworks
// rendered natively at 240x240 via ecoBio::BioCanvas + 60x60 Optical Bloom.
#include <Adafruit_GFX.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "Aquarium.h"
#include "EcoBioRenderer.h"
#include "FastReefMath.h"

namespace holidayTree {

class Scene {
 public:
  static constexpr int kNeedleCount = 320;
  static constexpr int kOrnamentCount = 38;
  static constexpr int kBaseDustCount = 72;
  static constexpr int kSnowCount = 36;
  static constexpr int kMaxFireworks = 5;
  static constexpr int kSparksPerFw = 32;
  static constexpr int kTrailLen = 5;

  struct Needle {
    float yNorm, angle, radius, droop, twPhase, twSpd;
    bool bright;
  };
  struct Ornament {
    float yNorm, angle, radius, phase;
    uint8_t colorIdx;
  };
  struct BaseDust {
    float angle, r, spd, phase;
  };
  struct Snow {
    float x, y, vy, drift, alpha;
  };
  struct Spark {
    float x, y, vx, vy, life, maxLife, gravity, drag;
    float tx[kTrailLen], ty[kTrailLen];
    uint8_t tCount;
    uint16_t color;
    bool active;
  };
  struct Firework {
    bool active = false;
    bool exploded = false;
    uint8_t style = 0; // 0=chrysanthemum, 1=golden willow, 2=double-ring
    float rx = 0, ry = 0, rvx = 0, rvy = 0, targetY = 0, flash = 0;
    float rtx[kTrailLen], rty[kTrailLen];
    uint8_t rtCount = 0;
    uint16_t color = 0xFFFF, color2 = 0xFFFF;
    Spark sparks[kSparksPerFw]{};
  };

  struct ThemePal {
    uint16_t core, needle, needleHi, ribbon, ribbon2, star, ring;
    uint16_t ornaments[4];
    uint16_t fwPalette[5];
  };

  static constexpr ThemePal kThemes[3] = {
    // 0: 冰雪极光青白
    {0x0AEF, 0x4F9F, 0xE7FF, 0xFFFF, 0x6F9F, 0xFFB8, 0x36BF,
     {0xFFA6, 0xFC7C, 0x87DF, 0xFFFF},
     {0x6FBF, 0xFFFF, 0xFF51, 0xFC5C, 0x8DB7}},
    // 1: 鎏金暖光圣诞
    {0x12E7, 0x3F93, 0xDFFD, 0xFF10, 0xFFDC, 0xFF2F, 0xFE2B,
     {0xFAEC, 0xFECB, 0xFFFF, 0xFCE9},
     {0xFF0F, 0xFB8B, 0xFFFF, 0x77F8, 0xFD4A}},
    // 2: 赛博星云粉紫
    {0x48CF, 0xD3DF, 0xA7DF, 0xFBF6, 0x779F, 0xFD5D, 0xBB3F,
     {0x67BF, 0xFF51, 0xFB9A, 0xFFFF},
     {0xFBDB, 0x67BF, 0xD43F, 0xFF50, 0xFFFF}},
  };

  Needle needles[kNeedleCount]{};
  Ornament ornaments[kOrnamentCount]{};
  BaseDust baseDust[kBaseDustCount]{};
  Snow snow[kSnowCount]{};
  Firework fireworks[kMaxFireworks]{};
  uint8_t theme = 0;
  float time = 0;
  float nextAutoFw = 0.55f;

  void begin(uint8_t savedTheme = 0) {
    theme = savedTheme <= 2 ? savedTheme : 0;
    rng_ = esp_random() ? esp_random() : 54321;

    // 36 depth-layered snowflakes
    for (int i = 0; i < kSnowCount; ++i) {
      snow[i] = {rnd(4, 236), rnd(4, 236), rnd(8, 25), rnd(0, 6.283f), rnd(0.28f, 0.72f)};
    }

    // 320 sculpted 3D stardust pine needles clustered into 7 drooping bough tiers
    constexpr int kTiers = 7;
    for (int i = 0; i < kNeedleCount; ++i) {
      const int tier = i % kTiers;
      const float tierBase = (tier + 0.45f) / kTiers;
      const float yNorm = clampf(tierBase + (rnd(0, 1) - 0.45f) * (0.95f / kTiers), 0.02f, 0.99f);
      const float maxR = 4.0f + std::pow(yNorm, 0.92f) * 58.0f;
      const float radialFill = 0.48f + 0.52f * std::sqrt(rnd(0, 1));
      const float angle = rnd(0, 6.283185f);
      const float boughFlute = 1.0f + 0.14f * reef::fastCos(angle * (5 + static_cast<int>(tier * 0.7f)));
      needles[i] = {yNorm, angle, maxR * radialFill * boughFlute, radialFill * radialFill * 5.2f,
                    rnd(0, 6.283f), rnd(2.2f, 6.7f), radialFill > 0.82f};
    }

    // 38 golden-spiral ornaments
    for (int i = 0; i < kOrnamentCount; ++i) {
      const float yNorm = 0.12f + std::sqrt((i + 0.4f) / kOrnamentCount) * 0.84f;
      ornaments[i] = {yNorm, i * 2.39996f, 6.0f + std::pow(yNorm, 0.92f) * 57.0f, rnd(0, 6.283f),
                      static_cast<uint8_t>(i & 3)};
    }

    // 72 swirling base stardust particles
    for (int i = 0; i < kBaseDustCount; ++i) {
      baseDust[i] = {(6.283185f * i) / kBaseDustCount, 22.0f + (i % 4) * 14.0f + rnd(0, 6.0f),
                     ((i & 1) == 0 ? 0.55f : -0.42f) * rnd(0.8f, 1.2f), rnd(0, 6.283f)};
    }
  }

  void launchFirework(bool centerBias = false) {
    const auto &th = kThemes[theme <= 2 ? theme : 0];
    for (auto &fw : fireworks) {
      if (!fw.active) {
        fw.active = true;
        fw.exploded = false;
        fw.flash = 0.0f;
        fw.style = static_cast<uint8_t>(rnd(0, 2.99f));
        const float targetX = centerBias ? rnd(42, 198) : (rnd(0, 1) > 0.5f ? rnd(24, 78) : rnd(162, 216));
        fw.targetY = rnd(24, 98);
        fw.rx = targetX + rnd(-6, 6);
        fw.ry = 226.0f;
        fw.rvx = rnd(-3, 3);
        fw.rvy = -std::sqrt(2.0f * 96.0f * std::max(40.0f, 226.0f - fw.targetY)) * 0.93f;
        fw.rtCount = 0;
        fw.color = th.fwPalette[static_cast<int>(rnd(0, 4.99f))];
        fw.color2 = th.fwPalette[static_cast<int>(rnd(0, 4.99f))];
        for (auto &sp : fw.sparks) sp.active = false;
        return;
      }
    }
  }

  void update(float dt) {
    dt = clampf(dt, 0.001f, 0.08f);
    time += dt;
    nextAutoFw -= dt;
    if (nextAutoFw <= 0) {
      launchFirework(false);
      nextAutoFw = rnd(0.85f, 2.15f);
    }

    for (auto &s : snow) {
      s.y += s.vy * dt;
      s.x += reef::fastSin(time * 1.2f + s.drift) * 6.5f * dt;
      if (s.y > 236.0f) { s.y = 4.0f; s.x = rnd(4, 236); }
    }

    for (auto &fw : fireworks) {
      if (!fw.active) continue;
      if (!fw.exploded) {
        if (fw.rtCount < kTrailLen) {
          fw.rtx[fw.rtCount] = fw.rx; fw.rty[fw.rtCount] = fw.ry; ++fw.rtCount;
        } else {
          for (int k = 1; k < kTrailLen; ++k) { fw.rtx[k - 1] = fw.rtx[k]; fw.rty[k - 1] = fw.rty[k]; }
          fw.rtx[kTrailLen - 1] = fw.rx; fw.rty[kTrailLen - 1] = fw.ry;
        }
        fw.rx += fw.rvx * dt;
        fw.ry += fw.rvy * dt;
        fw.rvy += 96.0f * dt;
        if (fw.ry <= fw.targetY || fw.rvy >= -12.0f) {
          fw.exploded = true;
          fw.flash = 1.0f;
          const int cnt = (fw.style == 2) ? kSparksPerFw : 28;
          for (int k = 0; k < cnt; ++k) {
            const bool inner = (fw.style == 2 && k >= 18);
            const int denom = inner ? (cnt - 18) : (fw.style == 2 ? 18 : cnt);
            const float ang = (6.283185f * (inner ? k - 18 : k)) / denom + rnd(-0.08f, 0.08f);
            const float spd = inner ? rnd(18, 30) : (fw.style == 1 ? rnd(34, 58) : rnd(30, 68));
            auto &sp = fw.sparks[k];
            sp.x = fw.rx; sp.y = fw.ry;
            sp.vx = reef::fastCos(ang) * spd;
            sp.vy = reef::fastSin(ang) * spd;
            sp.life = 0.0f;
            sp.maxLife = (fw.style == 1) ? rnd(1.45f, 2.05f) : rnd(0.90f, 1.45f);
            sp.gravity = (fw.style == 1) ? 44.0f : 28.0f;
            sp.drag = (fw.style == 1) ? 1.02f : 1.55f;
            sp.color = inner ? fw.color2 : fw.color;
            sp.tx[0] = fw.rx; sp.ty[0] = fw.ry;
            sp.tCount = 1;
            sp.active = true;
          }
        }
      } else {
        fw.flash = std::max(0.0f, fw.flash - dt * 5.2f);
        bool anyAlive = false;
        for (auto &sp : fw.sparks) {
          if (!sp.active) continue;
          sp.life += dt;
          if (sp.life >= sp.maxLife) { sp.active = false; continue; }
          anyAlive = true;
          const float damp = std::max(0.0f, 1.0f - sp.drag * dt);
          sp.vx *= damp;
          sp.vy = sp.vy * damp + sp.gravity * dt;
          sp.x += sp.vx * dt;
          sp.y += sp.vy * dt;
          if (sp.tCount < kTrailLen) {
            sp.tx[sp.tCount] = sp.x; sp.ty[sp.tCount] = sp.y; ++sp.tCount;
          } else {
            for (int k = 1; k < kTrailLen; ++k) { sp.tx[k - 1] = sp.tx[k]; sp.ty[k - 1] = sp.ty[k]; }
            sp.tx[kTrailLen - 1] = sp.x; sp.ty[kTrailLen - 1] = sp.y;
          }
        }
        if (!anyAlive) fw.active = false;
      }
    }
  }

  // Native 240x240 jewelry-grade holographic renderer with shared BioCanvas & 60x60 Optical Bloom
  void renderNative(ecoBio::BioCanvas &cv, uint16_t *buf, int W, float glowScale = 1.05f) const {
    if (!buf || W <= 0) return;
    cv.bind(buf, W);
    std::memset(buf, 0, static_cast<size_t>(W) * W * sizeof(uint16_t));

    const auto &th = kThemes[theme <= 2 ? theme : 0];
    const float sc = static_cast<float>(W) / 240.0f;
    const float cx = 120.0f * sc;
    const float topY = 40.0f * sc;
    const float treeH = 154.0f * sc;
    const float baseY = topY + treeH;
    const float spin = time * 0.68f;

    // 1. Soft atmospheric radial tree aura + base holographic reflection glow
    const uint16_t coreCal = ecoBio::cal565(th.core);
    const uint16_t ringCal = ecoBio::cal565(th.ring);
    const int acx = static_cast<int>(cx), acy = static_cast<int>(topY + treeH * 0.62f);
    const int ar = static_cast<int>(64.0f * sc), ar2 = ar * ar;
    for (int y = std::max(0, acy - ar); y <= std::min(W - 1, acy + ar); y += 2) {
      const int dy = y - acy, dy2 = dy * dy;
      uint16_t *r0 = buf + y * W;
      uint16_t *r1 = (y + 1 < W) ? (buf + (y + 1) * W) : r0;
      for (int x = std::max(0, acx - ar); x <= std::min(W - 1, acx + ar); x += 2) {
        const int d2 = (x - acx) * (x - acx) + dy2;
        if (d2 >= ar2) continue;
        const uint32_t g = static_cast<uint32_t>((ar2 - d2) * 76 / ar2);
        const uint16_t c = ecoBio::scale565(coreCal, g);
        if (!c) continue;
        r0[x] = c; if (x + 1 < W) r0[x + 1] = c;
        r1[x] = c; if (x + 1 < W) r1[x + 1] = c;
      }
    }
    const int fcy = static_cast<int>(baseY + 8.0f * sc);
    const int frx = static_cast<int>(64.0f * sc), fry = static_cast<int>(14.0f * sc);
    for (int y = std::max(0, fcy - fry); y <= std::min(W - 1, fcy + fry); ++y) {
      const float ny = static_cast<float>(y - fcy) / std::max(1, fry);
      const float ny2 = ny * ny;
      uint16_t *row = buf + y * W;
      for (int x = std::max(0, acx - frx); x <= std::min(W - 1, acx + frx); ++x) {
        const float nx = static_cast<float>(x - acx) / std::max(1, frx);
        const float d2 = nx * nx + ny2;
        if (d2 >= 1.0f) continue;
        const uint16_t c = ecoBio::scale565(ringCal, static_cast<uint32_t>((1.0f - d2) * 58.0f));
        if (c) row[x] = ecoBio::max565(row[x], c);
      }
    }

    // 2. Depth-layered snow
    for (const auto &s : snow) {
      const uint16_t sc_ = ecoBio::scale565(0xDFBF, static_cast<uint32_t>(s.alpha * 255.0f));
      cv.putMax(static_cast<int>(s.x * sc), static_cast<int>(s.y * sc), sc_);
    }

    // 3. Multi-style silk-trail fireworks with ignition flash core
    for (const auto &fw : fireworks) {
      if (!fw.active) continue;
      if (!fw.exploded) {
        for (int k = 1; k < fw.rtCount; ++k) {
          const float g = 0.35f + 0.65f * (static_cast<float>(k) / fw.rtCount);
          cv.drawAaSeg(fw.rtx[k - 1] * sc, fw.rty[k - 1] * sc, fw.rtx[k] * sc, fw.rty[k] * sc, fw.color, g, true);
        }
        cv.drawGlowDot(static_cast<int>(fw.rx * sc), static_cast<int>(fw.ry * sc), 0xFFFF);
      } else {
        if (fw.flash > 0.04f) {
          const int fx = static_cast<int>(fw.rx * sc), fy = static_cast<int>(fw.ry * sc);
          const uint16_t fc = ecoBio::scale565(fw.color, static_cast<uint32_t>(fw.flash * 240.0f));
          cv.drawGlowDot(fx, fy, fc);
          cv.drawGlowDot(fx - 1, fy, fc); cv.drawGlowDot(fx + 1, fy, fc);
          cv.drawGlowDot(fx, fy - 1, fc); cv.drawGlowDot(fx, fy + 1, fc);
        }
        for (const auto &sp : fw.sparks) {
          if (!sp.active) continue;
          const float frac = 1.0f - (sp.life / sp.maxLife);
          const float glitter = (frac < 0.4f) ? (0.35f + 0.65f * std::fabs(reef::fastSin(time * 32.0f + sp.x * 2.0f))) : 1.0f;
          const float alpha = frac * glitter;
          if (alpha < 0.05f) continue;
          for (int k = 1; k < sp.tCount; ++k) {
            const float segG = alpha * (0.28f + 0.72f * (static_cast<float>(k) / sp.tCount));
            cv.drawAaSeg(sp.tx[k - 1] * sc, sp.ty[k - 1] * sc, sp.tx[k] * sc, sp.ty[k] * sc, sp.color, segG);
          }
          cv.drawGlowDot(static_cast<int>(sp.x * sc), static_cast<int>(sp.y * sc),
                         ecoBio::scale565(sp.color, static_cast<uint32_t>(alpha * 255.0f)));
        }
      }
    }

    // 4. Swirling stardust vortex base
    for (const auto &d : baseDust) {
      const float a = d.angle + time * d.spd;
      const float px = cx + reef::fastCos(a) * d.r * sc;
      const float py = baseY + (7.0f + reef::fastSin(a) * (d.r * 0.2f)) * sc;
      const float depth = 0.35f + 0.65f * (reef::fastSin(a) * 0.5f + 0.5f);
      const float tw = 0.6f + 0.4f * reef::fastSin(time * 3.2f + d.phase);
      const uint16_t dc = ecoBio::scale565(th.ring, static_cast<uint32_t>(depth * tw * 210.0f));
      if (depth > 0.72f) cv.drawGlowDot(static_cast<int>(px), static_cast<int>(py), dc);
      else cv.putMax(static_cast<int>(px), static_cast<int>(py), ecoBio::cal565(dc));
    }

    // 5. 7-tier sculpted drooping bough filigree arcs (front hemisphere)
    for (int tier = 0; tier < 7; ++tier) {
      const float tNorm = (tier + 0.85f) / 7.0f;
      const float yBase = topY + tNorm * treeH;
      const float rBase = (7.0f + std::pow(tNorm, 0.92f) * 53.0f) * sc;
      const int flutes = 5 + static_cast<int>(tier * 0.7f);
      constexpr int kArcSteps = 18;
      ecoBio::Pt arc[kArcSteps + 1];
      for (int i = 0; i <= kArcSteps; ++i) {
        const float a = (3.14159265f * i) / kArcSteps;
        const float flute = 1.0f + 0.13f * reef::fastCos((a + spin) * flutes);
        const float sinA = reef::fastSin(a), cosA = reef::fastCos(a);
        arc[i] = {cx + cosA * rBase * flute * (1.0f + sinA * 0.12f),
                  yBase + sinA * (rBase * 0.16f) + (flute - 1.0f) * 10.0f * sc};
      }
      cv.drawPolyStroke(arc, kArcSteps + 1, th.needle, 0.52f);
    }

    // 6. 320 3D stardust pine needles (jewel-like holographic volume)
    for (const auto &n : needles) {
      const float a = n.angle + spin;
      const float sinA = reef::fastSin(a), cosA = reef::fastCos(a);
      const float persp = 1.0f + sinA * 0.15f;
      const int px = static_cast<int>(cx + cosA * n.radius * persp * sc);
      const int py = static_cast<int>(topY + n.yNorm * treeH + (sinA * n.radius * 0.15f + n.droop) * sc);
      const float depth = 0.25f + 0.75f * (sinA * 0.5f + 0.5f);
      const float tw = 0.55f + 0.45f * reef::fastSin(time * n.twSpd + n.twPhase);
      const uint16_t nc = ecoBio::scale565(n.bright ? th.needleHi : th.needle, static_cast<uint32_t>(depth * tw * 235.0f));
      if (n.bright && depth > 0.65f) cv.drawGlowDot(px, py, nc);
      else cv.putMax(px, py, ecoBio::cal565(nc));
    }

    // 7. Dual gossamer spiral starlight ribbons + 2 ascending glowing comet beads!
    const float cometU = 1.0f - std::fmod(time * 0.28f, 1.0f);
    constexpr int kRibSteps = 60;
    for (int arm = 0; arm < 2; ++arm) {
      const uint16_t ribCol = (arm == 0) ? th.ribbon : th.ribbon2;
      float px0 = 0, py0 = 0;
      for (int i = 0; i <= kRibSteps; ++i) {
        const float u = static_cast<float>(i) / kRibSteps;
        const float a = u * 23.8761f + spin + arm * 3.14159265f; // 3.8 turns
        const float r = (2.0f + std::pow(u, 0.94f) * 60.0f) * sc;
        const float sinA = reef::fastSin(a), cosA = reef::fastCos(a);
        const float px = cx + cosA * r * (1.0f + sinA * 0.15f);
        const float py = topY + u * treeH + sinA * r * 0.16f;
        const float depth = 0.28f + 0.72f * (sinA * 0.5f + 0.5f);
        if (i > 0) {
          cv.drawAaSeg(px0, py0, px, py, ribCol, 0.22f + depth * 0.72f, arm == 0 && depth > 0.65f, arm == 0 && depth > 0.78f);
        }
        px0 = px; py0 = py;
      }
      // Ascending comet bead
      const float ca = cometU * 23.8761f + spin + arm * 3.14159265f;
      const float cr = (2.0f + std::pow(cometU, 0.94f) * 60.0f) * sc;
      const float csin = reef::fastSin(ca), ccos = reef::fastCos(ca);
      const int bx = static_cast<int>(cx + ccos * cr * (1.0f + csin * 0.15f));
      const int by = static_cast<int>(topY + cometU * treeH + csin * cr * 0.16f);
      cv.drawGlowDot(bx, by, 0xFFFF);
      cv.putMax(bx - 1, by, 0xFFFF); cv.putMax(bx + 1, by, 0xFFFF);
      cv.putMax(bx, by - 1, 0xFFFF); cv.putMax(bx, by + 1, 0xFFFF);
    }

    // 8. 38 Breathing 3D ornaments
    for (const auto &o : ornaments) {
      const float a = o.angle + spin;
      const float sinA = reef::fastSin(a), cosA = reef::fastCos(a);
      const int px = static_cast<int>(cx + cosA * o.radius * (1.0f + sinA * 0.15f) * sc);
      const int py = static_cast<int>(topY + o.yNorm * treeH + sinA * o.radius * 0.15f * sc);
      const float depth = 0.25f + 0.75f * (sinA * 0.5f + 0.5f);
      const float pulse = 0.62f + 0.38f * reef::fastSin(time * 3.4f + o.phase);
      const uint16_t oc = ecoBio::scale565(th.ornaments[o.colorIdx], static_cast<uint32_t>(depth * pulse * 255.0f));
      cv.drawGlowDot(px, py, oc);
      if (depth > 0.76f) { cv.putMax(px + 1, py, oc); cv.putMax(px, py + 1, oc); }
    }

    // 9. Jewelry-grade double-layered 5-point star topper + diamond flare cross + 5 orbiting sparks!
    const float starY = topY - 7.0f * sc;
    const float starPulse = 0.86f + 0.14f * reef::fastSin(time * 3.8f);
    ecoBio::Pt outerStar[10], innerStar[10];
    for (int i = 0; i < 10; ++i) {
      const float a = -1.5707963f + (6.283185f * i) / 10.0f;
      const float rOut = ((i & 1) == 0 ? 12.0f : 4.2f) * starPulse * sc;
      const float rIn  = ((i & 1) == 0 ? 6.5f  : 2.3f) * starPulse * sc;
      outerStar[i] = {cx + reef::fastCos(a) * rOut, starY + reef::fastSin(a) * rOut};
      innerStar[i] = {cx + reef::fastCos(a) * rIn,  starY + reef::fastSin(a) * rIn};
    }
    cv.drawPolyStroke(outerStar, 10, th.star, 0.98f, true, true, 0xFFFF, 72, true, true);
    cv.drawPolyStroke(innerStar, 10, 0xFFFF, 0.92f, true);
    // Fine diamond flare cross
    const float fl = 19.0f * starPulse * sc;
    cv.drawAaSeg(cx - fl, starY, cx + fl, starY, 0xFFFF, 0.68f);
    cv.drawAaSeg(cx, starY - fl, cx, starY + fl, 0xFFFF, 0.68f);
    cv.drawGlowDot(static_cast<int>(cx), static_cast<int>(starY), 0xFFFF);
    for (int k = 0; k < 5; ++k) {
      const float oa = time * 1.9f + (6.283185f * k) / 5.0f;
      cv.drawGlowDot(static_cast<int>(cx + reef::fastCos(oa) * 14.0f * sc),
                     static_cast<int>(starY + reef::fastSin(oa) * 5.5f * sc), th.star);
    }

    // 10. 60x60 Optical Bloom (responds live to Studio glowSlider!)
    cv.applyBloom60(clampf(0.58f * glowScale, 0.18f, 1.15f));
  }

  // Fallback for ESP32-C3 (216x216 canvas without shared BioCanvas)
  void render(GFXcanvas16 &canvas) const {
    ecoBio::BioCanvas tmpCv;
    renderNative(tmpCv, canvas.getBuffer(), Aquarium::kSize, 1.0f);
  }

 private:
  uint32_t rng_ = 54321;
  static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
  float rnd(float lo, float hi) {
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
    return lo + (rng_ / 4294967295.0f) * (hi - lo);
  }
};

}  // namespace holidayTree
