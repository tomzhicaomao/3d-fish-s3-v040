#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>

// Bounded catch-up: do not turn 1 rendered second into 0.1 simulated seconds.
// Very long interruptions are explicitly counted instead of unbounded replay.
inline float simulationSeconds(uint32_t elapsedMs, bool completeScene) {
  return std::min<uint32_t>(elapsedMs, completeScene ? 1000u : 100u) * 0.001f;
}

struct FrameTiming {
  enum Stage : uint8_t {
    kSim = 0,
    kBg = 1,
    kAlgae = 2,
    kAnimals = 3,
    kBoids = 4,
    kParticles = 5,
    kBloom = 6,
    kHud = 7,
    kDmaWait = 8,
    kTotal = 9,
    kStageCount = 10
  };

  static constexpr int kStages = kStageCount;
  static constexpr int kHistorySize = 128;

  // Backward-compatible legacy accumulators and published averages (ms)
  uint64_t sim = 0, draw = 0, spi = 0, background = 0, animals = 0;
  uint32_t count = 0, droppedMs = 0;
  float simMs = 0.0f, drawMs = 0.0f, spiMs = 0.0f, backgroundMs = 0.0f, animalsMs = 0.0f;

  // 10-stage microsecond profiling accumulators and rolling window averages
  uint64_t stageSumUs[kStages]{};
  uint32_t stageCount = 0;
  float us[kStages]{};
  float ms[kStages]{};

  // Last 128 frame intervals (microseconds) for exact P99 frame time & P99 jitter
  uint32_t frameIntervalUs[kHistorySize]{};
  uint32_t historyCount = 0;
  uint32_t historyHead = 0;
  float p99Ms = 0.0f;
  float jitterP99Ms = 0.0f;

  // System telemetry updated from Core 0 / ESP-IDF
  uint32_t dmaLargestFree = 0;
  float core0Pct = 0.0f;
  float core1Pct = 0.0f;
  float chipTempC = 0.0f;
  float fps = 0.0f;

  static const char *stageName(int idx) {
    static constexpr const char *kNames[kStages] = {
      "sim", "bg", "algae", "animals", "boids",
      "particles", "bloom", "hud", "dmaWait", "total"
    };
    return (idx >= 0 && idx < kStages) ? kNames[idx] : "";
  }

  // Record a single inter-frame interval (us) into the 128-sample ring buffer
  void recordFrameInterval(uint32_t intervalUs) {
    frameIntervalUs[historyHead] = intervalUs;
    historyHead = (historyHead + 1u) & static_cast<uint32_t>(kHistorySize - 1);
    if (historyCount < static_cast<uint32_t>(kHistorySize)) ++historyCount;
  }

  // Backward-compatible 5-stage legacy recorder
  void record(uint32_t s, uint32_t d, uint32_t p, uint32_t b, uint32_t a) {
    sim += s;
    draw += d;
    spi += p;
    background += b;
    animals += a;
    ++count;

    const uint32_t totalUs = s + d + p;
    stageSumUs[kSim] += s;
    stageSumUs[kBg] += b;
    stageSumUs[kAnimals] += a;
    stageSumUs[kDmaWait] += p;
    stageSumUs[kTotal] += totalUs;
    ++stageCount;
    recordFrameInterval(totalUs);
  }

  // Full 10-stage microsecond recorder
  void recordStages(const uint32_t sUs[kStages], uint32_t frameIntervalOverrideUs = 0) {
    for (int i = 0; i < kStages; ++i) {
      stageSumUs[i] += sUs[i];
    }
    ++stageCount;

    // Keep legacy fields synchronized
    const uint32_t drawUs = sUs[kBg] + sUs[kAlgae] + sUs[kAnimals] +
                            sUs[kBoids] + sUs[kParticles] + sUs[kBloom] + sUs[kHud];
    sim += sUs[kSim];
    draw += drawUs;
    spi += sUs[kDmaWait];
    background += sUs[kBg];
    animals += sUs[kAnimals];
    ++count;

    const uint32_t intervalUs = frameIntervalOverrideUs ? frameIntervalOverrideUs : sUs[kTotal];
    recordFrameInterval(intervalUs);
  }

  void recordStages(uint32_t simUs, uint32_t bgUs, uint32_t algaeUs, uint32_t animalsUs,
                    uint32_t boidsUs, uint32_t particlesUs, uint32_t bloomUs,
                    uint32_t hudUs, uint32_t dmaWaitUs, uint32_t totalUs,
                    uint32_t frameIntervalOverrideUs = 0) {
    const uint32_t sUs[kStages] = {
      simUs, bgUs, algaeUs, animalsUs, boidsUs,
      particlesUs, bloomUs, hudUs, dmaWaitUs, totalUs
    };
    recordStages(sUs, frameIntervalOverrideUs);
  }

  void updateSystemTelemetry(uint32_t dmaFreeBytes, float c0Pct, float c1Pct,
                             float tempC, float measuredFps = -1.0f) {
    dmaLargestFree = dmaFreeBytes;
    core0Pct = c0Pct;
    core1Pct = c1Pct;
    chipTempC = tempC;
    if (measuredFps >= 0.0f) fps = measuredFps;
  }

  void publish() {
    if (count) {
      const float scale = 0.001f / static_cast<float>(count);
      simMs = static_cast<float>(sim) * scale;
      drawMs = static_cast<float>(draw) * scale;
      spiMs = static_cast<float>(spi) * scale;
      backgroundMs = static_cast<float>(background) * scale;
      animalsMs = static_cast<float>(animals) * scale;
    }
    sim = draw = spi = background = animals = 0;
    count = 0;

    if (stageCount) {
      const float invCount = 1.0f / static_cast<float>(stageCount);
      for (int i = 0; i < kStages; ++i) {
        us[i] = static_cast<float>(stageSumUs[i]) * invCount;
        ms[i] = us[i] * 0.001f;
        stageSumUs[i] = 0;
      }
      stageCount = 0;
    }

    // Exact nearest-rank P99 frame time and P99 consecutive jitter |dt_i - dt_{i-1}|
    if (historyCount > 0) {
      uint32_t chronological[kHistorySize];
      uint32_t sorted[kHistorySize];
      const uint32_t n = historyCount;
      const uint32_t oldest = (historyHead + static_cast<uint32_t>(kHistorySize) - n) &
                              static_cast<uint32_t>(kHistorySize - 1);
      uint64_t sumIntervalUs = 0;
      for (uint32_t i = 0; i < n; ++i) {
        const uint32_t v = frameIntervalUs[(oldest + i) & static_cast<uint32_t>(kHistorySize - 1)];
        chronological[i] = v;
        sorted[i] = v;
        sumIntervalUs += v;
      }
      std::sort(sorted, sorted + n);
      uint32_t p99Idx = (n * 99u + 99u) / 100u;
      if (p99Idx > 0) --p99Idx;
      if (p99Idx >= n) p99Idx = n - 1u;
      p99Ms = static_cast<float>(sorted[p99Idx]) * 0.001f;

      if (sumIntervalUs > 0) {
        fps = (1000000.0f * static_cast<float>(n)) / static_cast<float>(sumIntervalUs);
      }

      if (n >= 2) {
        uint32_t diffs[kHistorySize];
        const uint32_t dn = n - 1u;
        for (uint32_t i = 0; i < dn; ++i) {
          const uint32_t a = chronological[i];
          const uint32_t b = chronological[i + 1u];
          diffs[i] = (b >= a) ? (b - a) : (a - b);
        }
        std::sort(diffs, diffs + dn);
        uint32_t jIdx = (dn * 99u + 99u) / 100u;
        if (jIdx > 0) --jIdx;
        if (jIdx >= dn) jIdx = dn - 1u;
        jitterP99Ms = static_cast<float>(diffs[jIdx]) * 0.001f;
      } else {
        jitterP99Ms = 0.0f;
      }
    } else {
      p99Ms = 0.0f;
      jitterP99Ms = 0.0f;
    }
  }
};
