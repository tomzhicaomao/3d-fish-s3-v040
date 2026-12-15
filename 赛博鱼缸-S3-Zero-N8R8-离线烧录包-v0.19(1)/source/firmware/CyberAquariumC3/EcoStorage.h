#pragma once
// P2 A/B Dual-Slot Atomic Persistence + Write Throttling Scheduler.
// Supports LittleFS on ESP32-S3 and in-memory mock backend under AQUARIUM_HOST_SIM.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "EcoState.h"

#if !defined(AQUARIUM_HOST_SIM)
#include <LittleFS.h>
#endif

struct IEcoStorageBackend {
  virtual ~IEcoStorageBackend() = default;
  virtual bool readFile(const char *path, void *buf, size_t maxLen, size_t &outLen) = 0;
  virtual bool writeFile(const char *path, const void *buf, size_t len) = 0;
  virtual bool removeFile(const char *path) = 0;
};

#if !defined(AQUARIUM_HOST_SIM)
class LittleFSEcoBackend : public IEcoStorageBackend {
 public:
  bool readFile(const char *path, void *buf, size_t maxLen, size_t &outLen) override {
    outLen = 0;
    if (!path || !buf || !LittleFS.exists(path)) return false;
    File f = LittleFS.open(path, "r");
    if (!f) return false;
    const size_t fSize = static_cast<size_t>(f.size());
    const size_t toRead = std::min(maxLen, fSize);
    outLen = f.read(static_cast<uint8_t *>(buf), toRead);
    f.close();
    return outLen == fSize && outLen > 0;
  }

  bool writeFile(const char *path, const void *buf, size_t len) override {
    if (!path || !buf || len == 0) return false;
    File f = LittleFS.open(path, "w");
    if (!f) return false;
    const size_t written = f.write(static_cast<const uint8_t *>(buf), len);
    f.flush();
    f.close();
    return written == len;
  }

  bool removeFile(const char *path) override {
    if (!path) return false;
    return LittleFS.remove(path);
  }
};
#endif

// In-memory dual-slot backend for host unit tests and fault injection
class MemoryEcoBackend : public IEcoStorageBackend {
 public:
  static constexpr size_t kCap = 512;

  struct SlotMem {
    bool exists = false;
    size_t len = 0;
    uint8_t data[kCap]{};
  };

  SlotMem slotA{};
  SlotMem slotB{};

  SlotMem *resolve(const char *path) {
    if (!path) return nullptr;
    if (std::strcmp(path, "/eco_slot_a.bin") == 0) return &slotA;
    if (std::strcmp(path, "/eco_slot_b.bin") == 0) return &slotB;
    return nullptr;
  }

  bool readFile(const char *path, void *buf, size_t maxLen, size_t &outLen) override {
    outLen = 0;
    SlotMem *s = resolve(path);
    if (!s || !s->exists || !buf) return false;
    const size_t n = std::min(maxLen, s->len);
    if (n > 0) std::memcpy(buf, s->data, n);
    outLen = n;
    return true;
  }

  bool writeFile(const char *path, const void *buf, size_t len) override {
    SlotMem *s = resolve(path);
    if (!s || !buf || len > kCap) return false;
    std::memcpy(s->data, buf, len);
    s->len = len;
    s->exists = true;
    return true;
  }

  bool removeFile(const char *path) override {
    SlotMem *s = resolve(path);
    if (!s) return false;
    s->exists = false;
    s->len = 0;
    std::memset(s->data, 0, sizeof(s->data));
    return true;
  }
};

class EcoStorage {
 public:
  static constexpr const char *kSlotAPath = "/eco_slot_a.bin";
  static constexpr const char *kSlotBPath = "/eco_slot_b.bin";

  explicit EcoStorage(IEcoStorageBackend *backend = nullptr) : backend_(backend) {}

  void setBackend(IEcoStorageBackend *backend) { backend_ = backend; }

  int activeSlot() const { return activeSlot_; }
  uint32_t lastSeq() const { return lastSeq_; }

  bool load(EcoSnapshot &out) {
    if (!backend_) {
      initDefaultSnapshot(out);
      activeSlot_ = -1;
      lastSeq_ = 0;
      return false;
    }

    EcoSnapshot snapA{};
    EcoSnapshot snapB{};
    size_t lenA = 0, lenB = 0;
    const bool okA = backend_->readFile(kSlotAPath, &snapA, sizeof(EcoSnapshot), lenA) &&
                     lenA == sizeof(EcoSnapshot) && validateSnapshot(snapA);
    const bool okB = backend_->readFile(kSlotBPath, &snapB, sizeof(EcoSnapshot), lenB) &&
                     lenB == sizeof(EcoSnapshot) && validateSnapshot(snapB);

    if (okA && okB) {
      if (snapA.seq >= snapB.seq) {
        out = snapA;
        activeSlot_ = 0;
        lastSeq_ = snapA.seq;
      } else {
        out = snapB;
        activeSlot_ = 1;
        lastSeq_ = snapB.seq;
      }
      return true;
    }
    if (okA) {
      out = snapA;
      activeSlot_ = 0;
      lastSeq_ = snapA.seq;
      return true;
    }
    if (okB) {
      out = snapB;
      activeSlot_ = 1;
      lastSeq_ = snapB.seq;
      return true;
    }

    initDefaultSnapshot(out);
    activeSlot_ = -1;
    lastSeq_ = 0;
    return false;
  }

  bool saveAtomic(EcoSnapshot &snap) {
    if (!backend_) return false;
    const int targetSlot = (activeSlot_ == 0) ? 1 : 0;
    const char *targetPath = (targetSlot == 0) ? kSlotAPath : kSlotBPath;

    snap.seq = std::max(snap.seq, lastSeq_) + 1u;
    finalizeSnapshotCrc(snap);
    if (!validateSnapshot(snap)) return false;

    if (!backend_->writeFile(targetPath, &snap, sizeof(EcoSnapshot))) {
      return false;
    }
    activeSlot_ = targetSlot;
    lastSeq_ = snap.seq;
    return true;
  }

 private:
  IEcoStorageBackend *backend_ = nullptr;
  int activeSlot_ = -1;  // -1 = none, 0 = A, 1 = B
  uint32_t lastSeq_ = 0;
};

// Write throttling scheduler:
// - Periodic flush every 30 minutes (1800s)
// - Event-triggered (feed / mode switch / boid count change) debounced flush after 60s
// - Hard cap of <= 60 writes/day for Flash endurance protection
class EcoSaveScheduler {
 public:
  static constexpr float kPeriodicIntervalSec = 1800.0f;
  static constexpr float kEventDebounceSec = 60.0f;
  static constexpr uint32_t kMaxWritesPerDay = 60u;

  void reset() {
    timeSinceSaveSec_ = 0.0f;
    dirtyAgeSec_ = 0.0f;
    dayWindowSec_ = 0.0f;
    writesInDay_ = 0;
    dirty_ = false;
  }

  void markDirty() {
    dirty_ = true;
    dirtyAgeSec_ = 0.0f;
  }

  bool isDirty() const { return dirty_; }
  uint32_t writesInCurrentDay() const { return writesInDay_; }

  bool shouldFlush(float dt) {
    if (!std::isfinite(dt) || dt < 0.0f) return false;
    timeSinceSaveSec_ += dt;
    dayWindowSec_ += dt;
    if (dayWindowSec_ >= 86400.0f) {
      dayWindowSec_ = std::fmod(dayWindowSec_, 86400.0f);
      writesInDay_ = 0;
    }
    if (dirty_) {
      dirtyAgeSec_ += dt;
    }

    if (writesInDay_ >= kMaxWritesPerDay) {
      return false;
    }
    if (dirty_ && dirtyAgeSec_ >= kEventDebounceSec) {
      return true;
    }
    if (timeSinceSaveSec_ >= kPeriodicIntervalSec) {
      return true;
    }
    return false;
  }

  void onFlushed() {
    timeSinceSaveSec_ = 0.0f;
    dirtyAgeSec_ = 0.0f;
    dirty_ = false;
    ++writesInDay_;
  }

 private:
  float timeSinceSaveSec_ = 0.0f;
  float dirtyAgeSec_ = 0.0f;
  float dayWindowSec_ = 0.0f;
  uint32_t writesInDay_ = 0;
  bool dirty_ = false;
};
