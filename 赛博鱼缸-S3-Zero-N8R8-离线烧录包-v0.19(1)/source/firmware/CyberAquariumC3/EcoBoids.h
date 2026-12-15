#pragma once
// P2 Lightweight Neon Boids Schooling Fish (0..20, default 18, ~480B boid array).
// Zero Arduino dependencies: compiles identically on host C++17 and ESP32-S3 firmware.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "EcoBioRenderer.h"
#include "FastReefMath.h"

struct BoidThreat {
  float x = 0.0f;
  float y = 0.0f;
  float radius = 12.0f;
  bool isPredator = false;
};

struct NeonBoid {
  float x = 120.0f;
  float y = 110.0f;
  float vx = 24.0f;
  float vy = 0.0f;
  float phase = 0.0f;
  uint8_t colorIdx = 0;
  uint8_t pad[3]{};
};

static_assert(sizeof(NeonBoid) == 24, "NeonBoid must be compact (24 bytes; 20 boids = 480 bytes)");

class EcoBoidsSchool {
 public:
  static constexpr uint8_t kMaxBoids = 20;
  static constexpr uint8_t kDefaultBoids = 18;
  static constexpr float kMinX = 12.0f;
  static constexpr float kMaxX = 228.0f;
  static constexpr float kMinY = 24.0f;
  static constexpr float kMaxY = 206.0f;

  NeonBoid boids[kMaxBoids]{};

  EcoBoidsSchool() { reset(kDefaultBoids, 0x5EED1234u); }

  void reset(uint8_t initialCount = kDefaultBoids, uint32_t seed = 0x5EED1234u) {
    rng_ = seed ? seed : 0x5EED1234u;
    count_ = (initialCount > kMaxBoids) ? kMaxBoids : initialCount;
    for (uint8_t i = 0; i < kMaxBoids; ++i) {
      NeonBoid &b = boids[i];
      b.x = rnd(42.0f, 198.0f);
      b.y = rnd(52.0f, 174.0f);
      const float ang = rnd(0.0f, 6.2831853f);
      const float spd = rnd(22.0f, 36.0f);
      b.vx = reef::fastCos(ang) * spd;
      b.vy = reef::fastSin(ang) * spd;
      b.phase = rnd(0.0f, 6.2831853f);
      b.colorIdx = static_cast<uint8_t>(i % kPaletteCount);
    }
  }

  void setCount(uint8_t n) {
    count_ = (n > kMaxBoids) ? kMaxBoids : n;
  }

  uint8_t count() const { return count_; }

  void step(float dt, const BoidThreat *threats = nullptr, int threatCount = 0) {
    if (count_ == 0) return;
    if (!std::isfinite(dt) || dt <= 0.0f) return;
    const float h = clampf(dt, 0.001f, 0.08f);

    static constexpr float kSepDist = 14.5f;
    static constexpr float kSepDist2 = kSepDist * kSepDist;
    static constexpr float kAlignDist = 34.0f;
    static constexpr float kAlignDist2 = kAlignDist * kAlignDist;
    static constexpr float kCohDist = 42.0f;
    static constexpr float kCohDist2 = kCohDist * kCohDist;

    static constexpr float kMinSpeed = 16.0f;
    static constexpr float kCruiseMaxSpeed = 48.0f;
    static constexpr float kFleeMaxSpeed = 84.0f;

    float ax[kMaxBoids]{};
    float ay[kMaxBoids]{};
    bool fleeing[kMaxBoids]{};

    const int n = static_cast<int>(count_);
    for (int i = 0; i < n; ++i) {
      const NeonBoid &bi = boids[i];
      if (!std::isfinite(bi.x) || !std::isfinite(bi.y) || !std::isfinite(bi.vx) || !std::isfinite(bi.vy)) {
        continue;
      }

      float sepX = 0.0f, sepY = 0.0f;
      float aliX = 0.0f, aliY = 0.0f;
      float cohX = 0.0f, cohY = 0.0f;
      int aliN = 0, cohN = 0;

      for (int j = 0; j < n; ++j) {
        if (i == j) continue;
        const NeonBoid &bj = boids[j];
        const float dx = bi.x - bj.x;
        const float dy = bi.y - bj.y;
        const float d2 = dx * dx + dy * dy;
        if (d2 < 1e-4f) {
          sepX += ((i < j) ? -1.0f : 1.0f) * 8.0f;
          sepY += ((i & 1) ? 1.0f : -1.0f) * 4.0f;
          continue;
        }
        if (d2 < kSepDist2) {
          const float invD = 1.0f / std::sqrt(d2);
          const float w = (kSepDist * invD - 1.0f);
          sepX += dx * invD * w;
          sepY += dy * invD * w;
        }
        if (d2 < kAlignDist2) {
          aliX += bj.vx;
          aliY += bj.vy;
          ++aliN;
        }
        if (d2 < kCohDist2) {
          cohX += bj.x;
          cohY += bj.y;
          ++cohN;
        }
      }

      float fx = sepX * 92.0f;
      float fy = sepY * 92.0f;

      if (aliN > 0) {
        const float inv = 1.0f / static_cast<float>(aliN);
        fx += (aliX * inv - bi.vx) * 1.65f;
        fy += (aliY * inv - bi.vy) * 1.65f;
      }
      if (cohN > 0) {
        const float inv = 1.0f / static_cast<float>(cohN);
        fx += (cohX * inv - bi.x) * 1.25f;
        fy += (cohY * inv - bi.y) * 1.25f;
      }

      // Soft tank boundary steering (inward force well before hard walls, never wall-stuck)
      constexpr float kMarginX = 28.0f;
      constexpr float kMarginY = 24.0f;
      if (bi.x < kMinX + kMarginX) {
        const float t = (kMinX + kMarginX - bi.x) / kMarginX;
        fx += (95.0f + 140.0f * t) * t;
      } else if (bi.x > kMaxX - kMarginX) {
        const float t = (bi.x - (kMaxX - kMarginX)) / kMarginX;
        fx -= (95.0f + 140.0f * t) * t;
      }
      if (bi.y < kMinY + kMarginY) {
        const float t = (kMinY + kMarginY - bi.y) / kMarginY;
        fy += (95.0f + 140.0f * t) * t;
      } else if (bi.y > kMaxY - kMarginY) {
        const float t = (bi.y - (kMaxY - kMarginY)) / kMarginY;
        fy -= (95.0f + 140.0f * t) * t;
      }

      // Predator & large-creature scatter burst
      if (threats && threatCount > 0) {
        const int tc = std::min(threatCount, 8);
        for (int t = 0; t < tc; ++t) {
          const BoidThreat &th = threats[t];
          if (!th.isPredator && th.radius < 13.0f) continue;
          if (!std::isfinite(th.x) || !std::isfinite(th.y)) continue;
          const float scatterR = th.isPredator ? (th.radius + 38.0f) : (th.radius + 24.0f);
          const float dx = bi.x - th.x;
          const float dy = bi.y - th.y;
          const float d2 = dx * dx + dy * dy;
          if (d2 < scatterR * scatterR) {
            const float d = std::sqrt(std::max(0.25f, d2));
            const float urgency = 1.0f - (d / scatterR);
            const float push = (th.isPredator ? 420.0f : 260.0f) * urgency * urgency;
            const float nx = (d > 0.5f) ? (dx / d) : ((i & 1) ? 1.0f : -1.0f);
            const float ny = (d > 0.5f) ? (dy / d) : ((i & 2) ? 1.0f : -1.0f);
            fx += nx * push;
            fy += ny * push;
            fleeing[i] = true;
          }
        }
      }

      // Subtle organic cruise wander to prevent stagnant equilibrium
      fx += reef::fastCos(bi.phase * 0.37f + static_cast<float>(i) * 1.1f) * 9.0f;
      fy += reef::fastSin(bi.phase * 0.43f + static_cast<float>(i) * 1.7f) * 7.0f;

      ax[i] = fx;
      ay[i] = fy;
    }

    for (int i = 0; i < n; ++i) {
      NeonBoid &b = boids[i];
      if (!std::isfinite(b.x) || !std::isfinite(b.y) || !std::isfinite(b.vx) || !std::isfinite(b.vy)) {
        b.x = 120.0f;
        b.y = 110.0f;
        b.vx = 24.0f;
        b.vy = 4.0f;
        b.phase = 0.0f;
        continue;
      }

      b.vx += ax[i] * h;
      b.vy += ay[i] * h;

      const float maxSpd = fleeing[i] ? kFleeMaxSpeed : kCruiseMaxSpeed;
      float spd = std::hypot(b.vx, b.vy);
      if (!std::isfinite(spd) || spd < 1e-3f) {
        const float ang = static_cast<float>(i) * 0.7f;
        b.vx = reef::fastCos(ang) * kMinSpeed;
        b.vy = reef::fastSin(ang) * kMinSpeed;
        spd = kMinSpeed;
      } else if (spd > maxSpd) {
        const float s = maxSpd / spd;
        b.vx *= s;
        b.vy *= s;
        spd = maxSpd;
      } else if (spd < kMinSpeed) {
        const float s = kMinSpeed / spd;
        b.vx *= s;
        b.vy *= s;
        spd = kMinSpeed;
      }

      b.x += b.vx * h;
      b.y += b.vy * h;

      // Hard clamp inside [12..228] x [24..206] with inward velocity reflection (zero wall-stick)
      if (b.x < kMinX) {
        b.x = kMinX;
        b.vx = std::max(std::fabs(b.vx), kMinSpeed * 0.6f);
      } else if (b.x > kMaxX) {
        b.x = kMaxX;
        b.vx = -std::max(std::fabs(b.vx), kMinSpeed * 0.6f);
      }
      if (b.y < kMinY) {
        b.y = kMinY;
        b.vy = std::max(std::fabs(b.vy), kMinSpeed * 0.5f);
      } else if (b.y > kMaxY) {
        b.y = kMaxY;
        b.vy = -std::max(std::fabs(b.vy), kMinSpeed * 0.5f);
      }

      b.phase += h * (7.5f + spd * 0.16f);
      if (b.phase > 628.3185f) b.phase = std::fmod(b.phase, 6.2831853f);
    }
  }

  // Dual-segment wagging tail neon stroke rendering using BioCanvas::drawAaSeg & putMax
  void draw(ecoBio::BioCanvas &canvas, float glowScale = 1.0f) const {
    if (count_ == 0 || !canvas.buf || canvas.W <= 0) return;
    const float sc = static_cast<float>(canvas.W) / 240.0f;
    const float gain = clampf(0.82f * glowScale, 0.45f, 1.0f);

    for (uint8_t i = 0; i < count_; ++i) {
      const NeonBoid &b = boids[i];
      const float spd = std::hypot(b.vx, b.vy);
      const float inv = (spd > 1e-3f) ? (1.0f / spd) : 1.0f;
      const float hx = (spd > 1e-3f) ? (b.vx * inv) : 1.0f;
      const float hy = (spd > 1e-3f) ? (b.vy * inv) : 0.0f;
      const float nx = -hy;
      const float ny = hx;

      const float wag = reef::fastSin(b.phase) * 2.1f;
      const float x0 = (b.x + hx * 2.6f) * sc;
      const float y0 = (b.y + hy * 2.6f) * sc;
      const float x1 = (b.x - hx * 1.1f) * sc;
      const float y1 = (b.y - hy * 1.1f) * sc;
      const float x2 = (b.x - hx * 4.8f + nx * wag) * sc;
      const float y2 = (b.y - hy * 4.8f + ny * wag) * sc;

      const uint16_t bodyCol = kPalette[b.colorIdx % kPaletteCount];
      const uint16_t tailCol = ecoBio::scale565(bodyCol, 196u);

      canvas.drawAaSeg(x0, y0, x1, y1, bodyCol, gain, true, false);
      canvas.drawAaSeg(x1, y1, x2, y2, tailCol, gain * 0.78f, false, false);
      canvas.putMax(static_cast<int>(x0), static_cast<int>(y0),
                    ecoBio::lerp565(bodyCol, 0xFFFF, 140u));
    }
  }

 private:
  static constexpr int kPaletteCount = 6;
  static constexpr uint16_t kPalette[kPaletteCount] = {
    0x2F3F,  // electric cyan
    0x579F,  // neon aqua
    0x07DF,  // bioluminescent teal
    0x7FBF,  // ice blue
    0xFA7B,  // sakura neon
    0xFEA5,  // reef gold
  };

  uint8_t count_ = kDefaultBoids;
  uint32_t rng_ = 0x5EED1234u;

  static inline float clampf(float x, float lo, float hi) {
    return x < lo ? lo : (x > hi ? hi : x);
  }

  float rnd(float lo, float hi) {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return lo + (static_cast<float>(rng_) / 4294967295.0f) * (hi - lo);
  }
};
