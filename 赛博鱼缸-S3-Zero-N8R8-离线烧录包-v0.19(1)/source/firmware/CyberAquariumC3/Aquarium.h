#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Pure simulation; no display, Arduino or network dependencies.
class Aquarium {
 public:
  static constexpr int kSize = 216;
  static constexpr int kFishCount = 5;
  static constexpr int kFoodCount = 18;
  static constexpr int kBubbleCount = 10;
  static constexpr float kRayDepth = .82f;
  static constexpr float kRayMouth = 21;
  struct Fish {
    float x, y, vx, vy, targetX, targetY, turnTime, phase, chew;
    int radius;
    bool right;
  };
  struct Food { float x, y, age; bool active; };
  struct Bubble { float x, y, speed; int radius; };
  struct RaySwim { float time, heading, bank, stroke; };
  Fish fish[kFishCount]{};
  Food food[kFoodCount]{};
  Bubble bubbles[kBubbleCount]{};
  float time = 0;
  uint32_t meals = 0;
  RaySwim ray{};

  int fishCount() const { return fishCount_; }
  float marginX() const { return marginX_; }
  float minY() const { return minY_; }
  float maxY() const { return maxY_; }
  void setLayout(int count, float marginX, float minY=-1, float maxY=176, float speedScale=1,
                 bool raySwimming=false) {
    fishCount_ = std::max(1, std::min(kFishCount, count));
    marginX_ = clamp(marginX, 22, 80);
    minY_ = minY<0 ? (marginX_>22 ? 42 : 22) : clamp(minY,10,160);
    maxY_ = clamp(maxY,minY_+10,194);
    speedScale_ = clamp(speedScale,.25f,1.5f);
    if (raySwimming && !raySwimming_) {
      ray = {0, std::atan2(fish[0].vx, -fish[0].vy / kRayDepth), 0, 0};
    }
    raySwimming_ = raySwimming;
    for (auto &f : fish) {
      f.x = clamp(f.x, marginX_, kSize-marginX_);
      f.targetX = clamp(f.targetX, marginX_, kSize-marginX_);
      f.y = clamp(f.y, minY_, maxY_);
      f.targetY = clamp(f.targetY,minY_,maxY_);
    }
    for (auto &p : food) p.x=clamp(p.x, marginX_, kSize-marginX_);
  }

  void reset(uint32_t seed) {
    fishCount_ = kFishCount;
    marginX_ = 22;
    minY_ = 22; maxY_ = 176; speedScale_ = 1;
    raySwimming_ = false;
    ray = {};
    rng_ = seed ? seed : 1;
    time = 0;
    meals = 0;
    for (auto &p : food) p = {0, 0, 0, false};
    for (int i = 0; i < kFishCount; ++i) {
      fish[i] = {random(28, 188), random(35, 160), random(-8, 8), 0,
                 random(28, 188), random(30, 174), random(1, 4),
                 random(0, 6.28f), 0, 9 + i % 3 * 2, i % 2 == 0};
    }
    for (auto &b : bubbles)
      b = {random(15, 201), random(0, 210), random(8, 18),
           static_cast<int>(random(1, 3.9f))};
  }

  int activeFood() const {
    int count = 0;
    for (const auto &p : food) if (p.active) ++count;
    return count;
  }

  // Bounded allocation: no heap use even after repeated feeding.
  int feed() {
    int added = 0;
    const float center = random(marginX_+18, kSize-marginX_-18);
    for (auto &p : food) {
      if (!p.active) {
        const float top = std::max(marginX_>22 ? 34.0f : 10.0f,minY_-16);
        p = {center + random(-18, 18), random(top, top+14), 0, true};
        if (++added == 6) break;
      }
    }
    return added;
  }

  void update(float dt) {
    dt = clamp(dt, 0, 0.1f);
    time += dt;
    for (auto &p : food) {
      if (!p.active) continue;
      p.age += dt;
      p.y += 9 * dt;
      p.x = clamp(p.x + std::sin(time * 2 + p.y * .1f) * dt, marginX_, kSize-marginX_);
      if (p.y > 194 || p.age > 23) p.active = false;
    }
    for (auto &b : bubbles) {
      b.y -= b.speed * dt;
      if (b.y < -4) { b.y = 214; b.x = random(15, 201); }
    }
    for (int fishIndex=0; fishIndex<fishCount_; ++fishIndex) {
      auto &f=fish[fishIndex];
      f.turnTime -= dt;
      f.chew = std::max(0.0f, f.chew - dt);
      int nearest = -1;
      float best = 1e9f;
      for (int i = 0; i < kFoodCount; ++i) {
        if (!food[i].active) continue;
        const float dx = food[i].x - f.x;
        const float dy = food[i].y - f.y;
        const float distance = dx * dx + dy * dy;
        if (distance < best) { best = distance; nearest = i; }
      }
      if (raySwimming_) {
        updateRay(f, nearest, dt);
        continue;
      }
      if (nearest >= 0) {
        f.targetX = food[nearest].x;
        f.targetY = food[nearest].y;
        if (best < 100) {
          food[nearest].active = false;
          f.chew = .35f;
          ++meals;
        }
      } else if (f.turnTime <= 0 ||
                 std::hypot(f.targetX-f.x, f.targetY-f.y) < 10) {
        f.targetX = random(marginX_+3, kSize-marginX_-3);
        f.targetY = random(minY_+3, maxY_-2);
        f.turnTime = random(2, 6);
      }
      const float dx = f.targetX-f.x, dy = f.targetY-f.y;
      const float distance = std::max(1.0f, std::hypot(dx, dy));
      const float speed = (nearest >= 0 ? 38 : 14 + f.radius * .6f) * speedScale_;
      float aimX = dx / distance * speed;
      float aimY = dy / distance * speed * .65f;
      for (int otherIndex=0; otherIndex<fishCount_; ++otherIndex) {
        const auto &other=fish[otherIndex];
        if (&other == &f) continue;
        const float sx = f.x-other.x, sy = f.y-other.y;
        const float d2 = sx*sx + sy*sy;
        if (d2 > .1f && d2 < 500) {
          aimX += sx * 15 / std::max(25.0f, d2);
          aimY += sy * 15 / std::max(25.0f, d2);
        }
      }
      const float smoothing = std::min(1.0f, dt * 2.5f * speedScale_);
      f.vx += (aimX-f.vx)*smoothing;
      f.vy += (aimY-f.vy)*smoothing;
      f.x = clamp(f.x+f.vx*dt, marginX_, kSize-marginX_);
      f.y = clamp(f.y+f.vy*dt, minY_, maxY_);
      if (std::fabs(f.vx) > 2) f.right = f.vx > 0;
    }
  }

 private:
  int fishCount_ = kFishCount;
  float marginX_ = 22;
  float minY_ = 22;
  float maxY_ = 176;
  float speedScale_ = 1;
  bool raySwimming_ = false;
  uint32_t rng_ = 1;

  void updateRay(Fish &f, int nearest, float dt) {
    constexpr float pi = 3.14159265f;
    constexpr float tau = 2 * pi;
    constexpr float turnPeriod = .47f;
    ray.time += dt;

    // The tangent drives the glide, and a soft correction rejoins the route after feeding.
    const float angle = ray.time * turnPeriod + 2.7f;
    const float c = std::cos(angle), s = std::sin(angle);
    const float shape = std::cos(2 * angle), sweep = std::sin(2 * angle);
    float aimX = turnPeriod * (-35 * s + 10 * shape) + (108 + 35 * c + 5 * sweep - f.x) * .38f;
    float aimY = turnPeriod * (27 * c + 6 * sweep) + (103 + 27 * s - 3 * shape - f.y) * .38f;
    if (nearest >= 0) {
      auto &target = food[nearest];
      aimX = target.x - f.x;
      aimY = target.y - f.y;
      const float mouthX = std::sin(ray.heading) * kRayMouth;
      const float mouthY = -std::cos(ray.heading) * kRayMouth * kRayDepth;
      const float dx = aimX - mouthX, dy = aimY - mouthY;
      if (dx * dx + dy * dy < 49) {
        target.active = false;
        f.chew = .35f;
        ++meals;
      }
    }
    const float desiredHeading = std::atan2(aimX, -aimY / kRayDepth);
    float difference = desiredHeading - ray.heading;
    if (difference > pi) difference -= tau;
    if (difference < -pi) difference += tau;
    const float maxTurn = nearest >= 0 ? 1.9f : 1.1f;
    const float turn = clamp(difference * 2.6f, -maxTurn, maxTurn);
    ray.heading += turn * dt;
    if (ray.heading > pi) ray.heading -= tau;
    if (ray.heading < -pi) ray.heading += tau;
    ray.bank += (clamp(turn * .28f, -.34f, .34f) - ray.bank) * dt * 3.6f;

    const float distance = std::hypot(aimX, aimY);
    const float speed = nearest >= 0 ? clamp((distance - 10) * 1.15f, 7, 38 * speedScale_)
                                     : clamp(distance, 8, 21);
    const float glide = speed * (1 - .48f * std::min(1.0f, std::fabs(difference)));
    f.vx = std::sin(ray.heading) * glide;
    f.vy = -std::cos(ray.heading) * glide * kRayDepth;
    f.x = clamp(f.x + f.vx * dt, marginX_, kSize - marginX_);
    f.y = clamp(f.y + f.vy * dt, minY_, maxY_);
    if (std::fabs(f.vx) > 2) f.right = f.vx > 0;
    ray.stroke += (1.61f + glide * .023f) * dt;
    if (ray.stroke >= tau) ray.stroke -= tau;
  }

  static float clamp(float x, float low, float high) {
    return std::max(low, std::min(high, x));
  }
  float random(float low, float high) {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return low + (high-low) * (rng_ & 0xffffff) / 16777216.0f;
  }
};
