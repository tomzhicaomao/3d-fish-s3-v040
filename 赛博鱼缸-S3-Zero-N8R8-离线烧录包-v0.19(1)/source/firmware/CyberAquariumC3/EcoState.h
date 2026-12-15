#pragma once
// P2 Ecosystem Non-Lethal State Machine + Binary Snapshot Contract (v0.40-v0.50).
// Zero Arduino dependencies: compiles identically on host C++17 and ESP32-S3 firmware.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

static constexpr uint8_t kEcoModeObserver = 0;
static constexpr uint8_t kEcoModeKeeper = 1;
static constexpr uint8_t kEcoMaxBoids = 20;
static constexpr uint8_t kEcoDefaultBoids = 18;
static constexpr int kEcoMaxFish = 8;
static constexpr uint16_t kEcoSnapshotVersion = 1;

#pragma pack(push, 1)
struct FishEcoSlot {
  float hunger;        // 0.0 (full) .. 1.0 (hungry)
  float energy;        // 0.05 .. 1.0 (NON-LETHAL: never 0)
  float trust;         // 0.0 .. 1.0
  float boldness;      // 0.0 .. 1.0
  float ageSec;        // >= 0.0 simulated age in seconds
  uint8_t weakened;    // 0 = normal, 1 = weakened (slow swim + hide near bottom)
  uint8_t reserved[3];
};

struct EcoSnapshot {
  char magic[4];                  // {'E','C','O','2'}
  uint16_t version;               // 1
  uint8_t mode;                   // 0 = Observer, 1 = Keeper
  uint8_t boidCount;              // 0..20, default 18
  uint32_t seq;                   // monotonically increasing sequence number
  float algae;                    // 0.0f..1.0f
  uint32_t meals;                 // cumulative meal counter
  FishEcoSlot fish[kEcoMaxFish];  // 8 hero creature slots
  uint32_t crc32;                 // IEEE 802.3 CRC32 over all preceding bytes
};
#pragma pack(pop)

static_assert(sizeof(FishEcoSlot) == 24, "FishEcoSlot binary layout must be 24 bytes");
static_assert(sizeof(EcoSnapshot) == 216, "EcoSnapshot binary layout must be 216 bytes");

inline uint32_t computeCrc32(const void *data, size_t len) {
  const uint8_t *bytes = static_cast<const uint8_t *>(data);
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; ++i) {
    crc ^= bytes[i];
    for (int b = 0; b < 8; ++b) {
      crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
    }
  }
  return crc ^ 0xFFFFFFFFu;
}

inline void initDefaultFishSlot(FishEcoSlot &slot) {
  slot.hunger = 0.20f;
  slot.energy = 1.00f;
  slot.trust = 0.30f;
  slot.boldness = 0.50f;
  slot.ageSec = 0.0f;
  slot.weakened = 0;
  slot.reserved[0] = 0;
  slot.reserved[1] = 0;
  slot.reserved[2] = 0;
}

inline void finalizeSnapshotCrc(EcoSnapshot &snap) {
  snap.magic[0] = 'E';
  snap.magic[1] = 'C';
  snap.magic[2] = 'O';
  snap.magic[3] = '2';
  snap.version = kEcoSnapshotVersion;
  snap.crc32 = computeCrc32(&snap, offsetof(EcoSnapshot, crc32));
}

inline void initDefaultSnapshot(EcoSnapshot &snap) {
  std::memset(&snap, 0, sizeof(snap));
  snap.magic[0] = 'E';
  snap.magic[1] = 'C';
  snap.magic[2] = 'O';
  snap.magic[3] = '2';
  snap.version = kEcoSnapshotVersion;
  snap.mode = kEcoModeObserver;
  snap.boidCount = kEcoDefaultBoids;
  snap.seq = 0;
  snap.algae = 0.08f;
  snap.meals = 0;
  for (int i = 0; i < kEcoMaxFish; ++i) {
    initDefaultFishSlot(snap.fish[i]);
  }
  finalizeSnapshotCrc(snap);
}

inline bool validateSnapshot(const EcoSnapshot &snap) {
  if (snap.magic[0] != 'E' || snap.magic[1] != 'C' || snap.magic[2] != 'O' || snap.magic[3] != '2') {
    return false;
  }
  if (snap.version != kEcoSnapshotVersion) return false;
  if (snap.mode > kEcoModeKeeper) return false;
  if (snap.boidCount > kEcoMaxBoids) return false;
  if (!std::isfinite(snap.algae) || snap.algae < 0.0f || snap.algae > 1.0f) return false;

  for (int i = 0; i < kEcoMaxFish; ++i) {
    const FishEcoSlot &f = snap.fish[i];
    if (!std::isfinite(f.hunger) || f.hunger < 0.0f || f.hunger > 1.0f) return false;
    if (!std::isfinite(f.energy) || f.energy < 0.05f || f.energy > 1.0f) return false;
    if (!std::isfinite(f.trust) || f.trust < 0.0f || f.trust > 1.0f) return false;
    if (!std::isfinite(f.boldness) || f.boldness < 0.0f || f.boldness > 1.0f) return false;
    if (!std::isfinite(f.ageSec) || f.ageSec < 0.0f) return false;
    if (f.weakened > 1u) return false;
  }

  const uint32_t expected = computeCrc32(&snap, offsetof(EcoSnapshot, crc32));
  return snap.crc32 == expected;
}

class EcoLifecycle {
 public:
  static constexpr int kMaxFish = kEcoMaxFish;
  static constexpr float kMinEnergy = 0.05f;
  static constexpr float kWeakenedEnterEnergy = 0.15f;
  static constexpr float kWeakenedExitEnergy = 0.35f;
  static constexpr float kHungerPerSec = 0.50f / 86400.0f;

  uint8_t mode = kEcoModeObserver;
  uint8_t boidCount = kEcoDefaultBoids;
  uint32_t seq = 0;
  float algae = 0.08f;
  uint32_t meals = 0;
  FishEcoSlot fish[kMaxFish]{};
  bool dirty = false;

  EcoLifecycle() { reset(); }

  void reset() {
    mode = kEcoModeObserver;
    boidCount = kEcoDefaultBoids;
    seq = 0;
    algae = 0.08f;
    meals = 0;
    for (int i = 0; i < kMaxFish; ++i) {
      initDefaultFishSlot(fish[i]);
    }
    dirty = false;
  }

  void setMode(uint8_t newMode) {
    const uint8_t clamped = (newMode == kEcoModeKeeper) ? kEcoModeKeeper : kEcoModeObserver;
    if (clamped != mode) {
      mode = clamped;
      if (mode == kEcoModeObserver) {
        for (int i = 0; i < kMaxFish; ++i) {
          fish[i].weakened = 0;
        }
      }
      dirty = true;
    }
  }

  void setBoidCount(uint8_t count) {
    const uint8_t clamped = (count > kEcoMaxBoids) ? kEcoMaxBoids : count;
    if (clamped != boidCount) {
      boidCount = clamped;
      dirty = true;
    }
  }

  void clearDirty() { dirty = false; }

  void onFeed(int fishIdx, float amount = 1.0f) {
    if (fishIdx < 0 || fishIdx >= kMaxFish) return;
    if (!std::isfinite(amount) || amount <= 0.0f) return;
    const float amt = clampf(amount, 0.05f, 2.0f);
    FishEcoSlot &f = fish[fishIdx];
    sanitizeSlot(f);
    f.hunger = clampf(f.hunger - 0.52f * amt, 0.0f, 1.0f);
    f.energy = clampf(f.energy + 0.15f * amt, kMinEnergy, 1.0f);
    f.trust = clampf(f.trust + 0.04f * amt, 0.0f, 1.0f);
    f.boldness = clampf(f.boldness + 0.025f * amt, 0.0f, 1.0f);
    if (f.energy >= kWeakenedExitEnergy) {
      f.weakened = 0;
    }
    ++meals;
    dirty = true;
  }

  void onTankFeed(float amount = 1.0f, int activeFishCount = kMaxFish) {
    if (!std::isfinite(amount) || amount <= 0.0f) return;
    const float amt = clampf(amount, 0.05f, 2.0f);
    const int n = std::max(0, std::min(kMaxFish, activeFishCount));
    for (int i = 0; i < n; ++i) {
      FishEcoSlot &f = fish[i];
      sanitizeSlot(f);
      f.hunger = clampf(f.hunger - 0.52f * amt, 0.0f, 1.0f);
      f.energy = clampf(f.energy + 0.15f * amt, kMinEnergy, 1.0f);
      f.trust = clampf(f.trust + 0.035f * amt, 0.0f, 1.0f);
      f.boldness = clampf(f.boldness + 0.02f * amt, 0.0f, 1.0f);
      if (f.energy >= kWeakenedExitEnergy) {
        f.weakened = 0;
      }
    }
    ++meals;
    dirty = true;
  }

  void step(float dt, bool hasCleaner, int activeFishCount) {
    if (!std::isfinite(dt) || dt <= 0.0f) return;
    const int nActive = std::max(0, std::min(kMaxFish, activeFishCount));

    if (!std::isfinite(algae)) algae = 0.08f;

    if (mode == kEcoModeObserver) {
      // Observer mode: low decorative algae, mild hunger (~0.20), full energy, never weakened
      const float targetAlgae = hasCleaner ? 0.05f : 0.09f;
      const float algaeRate = std::min(1.0f, dt * (2.0f / 3600.0f));
      algae = clampf(algae + (targetAlgae - algae) * algaeRate, 0.0f, 0.14f);

      const float relax = std::min(1.0f, dt * 0.02f);
      for (int i = 0; i < kMaxFish; ++i) {
        FishEcoSlot &f = fish[i];
        sanitizeSlot(f);
        f.hunger = clampf(f.hunger + (0.20f - f.hunger) * relax, 0.15f, 0.25f);
        f.energy = clampf(f.energy + (1.0f - f.energy) * std::min(1.0f, dt * 0.05f), 0.95f, 1.0f);
        f.weakened = 0;
        if (i < nActive) {
          f.ageSec = sanitizeAge(f.ageSec + dt);
        }
      }
      return;
    }

    // Keeper mode: non-lethal ecosystem dynamics
    if (hasCleaner) {
      // Benthic cleaners actively suppress algae toward low baseline (< 0.15)
      constexpr float kCleanerBaseline = 0.07f;
      if (algae > kCleanerBaseline) {
        const float decay = (0.22f / 86400.0f) * dt;
        algae = std::max(kCleanerBaseline, algae - decay);
      } else {
        const float microGrowth = (0.01f / 86400.0f) * dt;
        algae = std::min(kCleanerBaseline, algae + microGrowth);
      }
    } else {
      // Without cleaners, algae slowly accumulates over days up to 1.0
      const float bioLoad = 0.10f + 0.012f * static_cast<float>(nActive);
      algae = clampf(algae + (bioLoad / 86400.0f) * dt, 0.0f, 1.0f);
    }

    for (int i = 0; i < kMaxFish; ++i) {
      FishEcoSlot &f = fish[i];
      sanitizeSlot(f);

      if (i < nActive) {
        f.ageSec = sanitizeAge(f.ageSec + dt);
      }

      // Hunger climbs ~0.50 per simulated day
      f.hunger = clampf(f.hunger + kHungerPerSec * dt, 0.0f, 1.0f);

      // Energy drain from high hunger (>0.65) and/or high algae (>0.50)
      float energyDelta = 0.0f;
      if (f.hunger > 0.65f) {
        const float excessH = (f.hunger - 0.65f) / 0.35f;
        energyDelta -= excessH * (0.36f / 86400.0f) * dt;
      } else if (f.hunger < 0.45f && algae <= 0.50f) {
        // Well-fed fish in clean water gently recover energy
        energyDelta += (0.12f / 86400.0f) * dt;
      }

      if (algae > 0.50f) {
        const float excessA = (algae - 0.50f) / 0.50f;
        energyDelta -= excessA * (0.10f / 86400.0f) * dt;
      }

      // NON-LETHAL INVARIANT: energy is strictly clamped to [0.05, 1.0]
      f.energy = clampf(f.energy + energyDelta, kMinEnergy, 1.0f);

      // Hysteresis for weakened state: enter < 0.15, exit >= 0.35
      if (f.energy < kWeakenedEnterEnergy) {
        f.weakened = 1;
      } else if (f.energy >= kWeakenedExitEnergy) {
        f.weakened = 0;
      }

      // Subtle behavioral shift when weakened
      if (f.weakened) {
        f.boldness = clampf(f.boldness - (0.04f / 86400.0f) * dt, 0.15f, 1.0f);
        f.trust = clampf(f.trust - (0.02f / 86400.0f) * dt, 0.10f, 1.0f);
      }
    }
  }

  void exportSnapshot(EcoSnapshot &out) const {
    std::memset(&out, 0, sizeof(out));
    out.magic[0] = 'E';
    out.magic[1] = 'C';
    out.magic[2] = 'O';
    out.magic[3] = '2';
    out.version = kEcoSnapshotVersion;
    out.mode = (mode == kEcoModeKeeper) ? kEcoModeKeeper : kEcoModeObserver;
    out.boidCount = (boidCount > kEcoMaxBoids) ? kEcoMaxBoids : boidCount;
    out.seq = seq;
    out.algae = clampf(std::isfinite(algae) ? algae : 0.08f, 0.0f, 1.0f);
    out.meals = meals;
    for (int i = 0; i < kMaxFish; ++i) {
      out.fish[i] = fish[i];
      sanitizeSlot(out.fish[i]);
      out.fish[i].reserved[0] = 0;
      out.fish[i].reserved[1] = 0;
      out.fish[i].reserved[2] = 0;
    }
    finalizeSnapshotCrc(out);
  }

  bool importSnapshot(const EcoSnapshot &in) {
    if (!validateSnapshot(in)) return false;
    mode = in.mode;
    boidCount = in.boidCount;
    seq = in.seq;
    algae = clampf(in.algae, 0.0f, 1.0f);
    meals = in.meals;
    for (int i = 0; i < kMaxFish; ++i) {
      fish[i] = in.fish[i];
      sanitizeSlot(fish[i]);
    }
    dirty = false;
    return true;
  }

 private:
  static inline float clampf(float x, float lo, float hi) {
    return x < lo ? lo : (x > hi ? hi : x);
  }

  static inline float sanitizeAge(float a) {
    if (!std::isfinite(a) || a < 0.0f) return 0.0f;
    return a;
  }

  static inline void sanitizeSlot(FishEcoSlot &f) {
    f.hunger = clampf(std::isfinite(f.hunger) ? f.hunger : 0.20f, 0.0f, 1.0f);
    f.energy = clampf(std::isfinite(f.energy) ? f.energy : 1.00f, kMinEnergy, 1.0f);
    f.trust = clampf(std::isfinite(f.trust) ? f.trust : 0.30f, 0.0f, 1.0f);
    f.boldness = clampf(std::isfinite(f.boldness) ? f.boldness : 0.50f, 0.0f, 1.0f);
    f.ageSec = sanitizeAge(f.ageSec);
    f.weakened = f.weakened ? 1u : 0u;
  }
};
