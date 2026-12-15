#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

/**
 * Lock-Free Single-Producer Single-Consumer (SPSC) Command Ring Buffer (Core 0 -> Core 1).
 *
 * - Fixed power-of-2 capacity (default 32 slots), zero dynamic allocation, 100% portable C++17.
 * - Uses std::atomic<uint32_t> with memory_order_acquire / memory_order_release.
 * - Producer (Core 0 WebServer / peripherals) calls push(); Consumer (Core 1 render loop) calls pop().
 */
namespace coreCmd {

enum class CommandType : uint8_t {
  None = 0,
  Feed,
  Fountain,
  SetDecor,
  SetTune,
  SetEcoMode,
  SetBoidCount,
  SetCamera,
  SetScene,
  SetRoster,
  HolidayFirework,
  HolidayTheme,
  ReloadCustomFish,
  SyncWeather,
  SetMirror,
  SetRotation,
};

struct CoreCommand {
  CommandType type = CommandType::None;
  uint8_t u8a = 0;
  uint8_t u8b = 0;
  uint8_t u8c = 0;
  int32_t i32 = 0;
  float f0 = 0.0f;
  float f1 = 0.0f;
  float f2 = 0.0f;
  float f3 = 0.0f;
  char text[32] = {};

  static void copyText(char (&dst)[32], const char *src) {
    if (!src) {
      dst[0] = '\0';
      return;
    }
    std::strncpy(dst, src, sizeof(dst) - 1);
    dst[sizeof(dst) - 1] = '\0';
  }

  static CoreCommand makeFeed(bool sinking = false) {
    CoreCommand c;
    c.type = CommandType::Feed;
    c.u8a = sinking ? 1 : 0;
    return c;
  }

  static CoreCommand makeFountain() {
    CoreCommand c;
    c.type = CommandType::Fountain;
    return c;
  }

  static CoreCommand makeSetDecor(const char *decorId) {
    CoreCommand c;
    c.type = CommandType::SetDecor;
    copyText(c.text, decorId);
    return c;
  }

  static CoreCommand makeSetTune(float speed, float glow, float density = 0.0f, float extra = 0.0f) {
    CoreCommand c;
    c.type = CommandType::SetTune;
    c.f0 = speed;
    c.f1 = glow;
    c.f2 = density;
    c.f3 = extra;
    return c;
  }

  static CoreCommand makeSetEcoMode(uint8_t mode) {
    CoreCommand c;
    c.type = CommandType::SetEcoMode;
    c.u8a = mode;
    return c;
  }

  static CoreCommand makeSetBoidCount(uint8_t count) {
    CoreCommand c;
    c.type = CommandType::SetBoidCount;
    c.u8a = count;
    return c;
  }

  static CoreCommand makeSetCamera(uint8_t pwmKhz, uint8_t blackFloor, uint8_t lockFps) {
    CoreCommand c;
    c.type = CommandType::SetCamera;
    c.u8a = pwmKhz;
    c.u8b = blackFloor;
    c.u8c = lockFps;
    return c;
  }

  static CoreCommand makeSetScene(const char *sceneId) {
    CoreCommand c;
    c.type = CommandType::SetScene;
    copyText(c.text, sceneId);
    return c;
  }

  static CoreCommand makeSetRoster(const char *rosterSpec, int32_t slot = -1) {
    CoreCommand c;
    c.type = CommandType::SetRoster;
    c.i32 = slot;
    copyText(c.text, rosterSpec);
    return c;
  }

  static CoreCommand makeHolidayFirework() {
    CoreCommand c;
    c.type = CommandType::HolidayFirework;
    return c;
  }

  static CoreCommand makeHolidayTheme(uint8_t theme) {
    CoreCommand c;
    c.type = CommandType::HolidayTheme;
    c.u8a = theme;
    return c;
  }

  static CoreCommand makeReloadCustomFish() {
    CoreCommand c;
    c.type = CommandType::ReloadCustomFish;
    return c;
  }

  static CoreCommand makeSyncWeather(int32_t weatherCode, bool raining, bool snowing, float tempC) {
    CoreCommand c;
    c.type = CommandType::SyncWeather;
    c.i32 = weatherCode;
    c.u8a = raining ? 1 : 0;
    c.u8b = snowing ? 1 : 0;
    c.f0 = tempC;
    return c;
  }

  static CoreCommand makeSetMirror(bool mirror) {
    CoreCommand c;
    c.type = CommandType::SetMirror;
    c.u8a = mirror ? 1 : 0;
    return c;
  }

  static CoreCommand makeSetRotation(uint8_t rotation) {
    CoreCommand c;
    c.type = CommandType::SetRotation;
    c.u8a = rotation & 3u;
    return c;
  }
};

template <size_t Capacity = 32>
class CommandQueue {
  static_assert(Capacity >= 2 && (Capacity & (Capacity - 1)) == 0,
                "CommandQueue Capacity must be a power of 2 >= 2");

 public:
  static constexpr size_t kCapacity = Capacity;
  static constexpr uint32_t kMask = static_cast<uint32_t>(Capacity - 1);

  /** Producer-only: pushes a command. Returns false if full (no overwrite). */
  bool push(const CoreCommand &cmd) {
    const uint32_t head = head_.load(std::memory_order_relaxed);
    const uint32_t tail = tail_.load(std::memory_order_acquire);
    if (static_cast<uint32_t>(head - tail) >= static_cast<uint32_t>(Capacity)) {
      dropped_.fetch_add(1, std::memory_order_relaxed);
      return false;
    }
    ring_[head & kMask] = cmd;
    head_.store(head + 1u, std::memory_order_release);
    return true;
  }

  /** Consumer-only: pops the oldest command. Returns false if empty. */
  bool pop(CoreCommand &out) {
    const uint32_t tail = tail_.load(std::memory_order_relaxed);
    const uint32_t head = head_.load(std::memory_order_acquire);
    if (head == tail) {
      return false;
    }
    out = ring_[tail & kMask];
    tail_.store(tail + 1u, std::memory_order_release);
    return true;
  }

  bool empty() const {
    return head_.load(std::memory_order_acquire) == tail_.load(std::memory_order_acquire);
  }

  bool full() const {
    return size() >= static_cast<uint32_t>(Capacity);
  }

  uint32_t size() const {
    const uint32_t head = head_.load(std::memory_order_acquire);
    const uint32_t tail = tail_.load(std::memory_order_acquire);
    return static_cast<uint32_t>(head - tail);
  }

  constexpr uint32_t capacity() const { return static_cast<uint32_t>(Capacity); }

  uint32_t droppedCount() const { return dropped_.load(std::memory_order_relaxed); }

  /** Only safe to call when producer and consumer are quiesced. */
  void clear() {
    head_.store(0, std::memory_order_relaxed);
    tail_.store(0, std::memory_order_relaxed);
    dropped_.store(0, std::memory_order_relaxed);
  }

 private:
  CoreCommand ring_[Capacity] = {};
  std::atomic<uint32_t> head_{0};
  std::atomic<uint32_t> tail_{0};
  std::atomic<uint32_t> dropped_{0};
};

}  // namespace coreCmd
