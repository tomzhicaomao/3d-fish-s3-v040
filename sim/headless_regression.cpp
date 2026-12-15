// Headless Host Regression Suite for 3d-fish v0.40-v0.50 (ESP32-S3 P1/P2)
// Compiles the actual firmware C++ headers directly on PC via -DAQUARIUM_HOST_SIM.

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "BoardProfile.h"
#include "FrameTiming.h"
#include "EcoBioRenderer.h"
#include "EcoState.h"
#include "EcoBoids.h"
#include "EcoStorage.h"
#include "EcoReefScene.h"
#include "DisplayDriverS3.h"
#include "AmbientLedS3.h"
#include "ThermalWakeS3.h"
#include "CommandQueue.h"

namespace {

struct PixelStats {
  int black0 = 0;
  int green0020 = 0;
  int dimBleed1to8 = 0;
  int brightPixels = 0;
};

static PixelStats analyzeFrame(const uint16_t *buf, int n) {
  PixelStats st{};
  for (int i = 0; i < n; ++i) {
    const uint16_t c = buf[i];
    if (c == 0x0000) {
      ++st.black0;
    } else {
      if (c == 0x0020) ++st.green0020;
      const int r8 = ((c >> 11) & 0x1F) << 3;
      const int g8 = ((c >> 5) & 0x3F) << 2;
      const int b8 = (c & 0x1F) << 3;
      const int peak = std::max(r8, std::max(g8, b8));
      if (peak >= 1 && peak <= 8) ++st.dimBleed1to8;
      else ++st.brightPixels;
    }
  }
  return st;
}

static void testP1BloomAndBoidsOverhead() {
  printf("=== [Gate 1] P1 Pure-Black Bloom Histogram & Boids Overhead ===\n");
  constexpr int W = 240;
  constexpr int N = W * W;
  std::vector<uint16_t> fb(N, 0);

  ecoReef::Scene scene;
  scene.beginHost("whale_shark,neon_shark,manta_ray,arowana,sea_turtle,lionfish,goldfish_veil,clownfish", 42);
  scene.setDecorId("pure_holo");
  scene.glowScale = 1.05f;
  scene.setBoidCount(18);
  for (int i = 0; i < 60; ++i) scene.update(0.033f, false);

  // Measure pure-black background bleed on default pure_holo preset (8 hero fish, glow=1.05)
  ecoReef::Scene holoScene;
  holoScene.beginHost(ecoReef::PRESETS[0].items, 42);
  holoScene.setDecorId("pure_holo");
  holoScene.glowScale = 1.05f;
  holoScene.setBoidCount(0);
  for (int i = 0; i < 60; ++i) holoScene.update(0.033f, false);

  const uint8_t floors[3] = {0, 10, 14};
  for (uint8_t fl : floors) {
    holoScene.bioCanvas.setBlackFloor(fl);
    holoScene.renderNative(fb.data(), W, 1.5f, false, 12, 0, false);
    const auto st = analyzeFrame(fb.data(), N);
    const double bleedPct = 100.0 * st.dimBleed1to8 / double(N);
    printf("  [pure_holo] floor=%2u -> black=%5d  0x0020=%4d  dimBleed(1..8)=%4d (%.2f%%)  bright=%5d\n",
           fl, st.black0, st.green0020, st.dimBleed1to8, bleedPct, st.brightPixels);
    if (fl == 10) {
      assert(st.green0020 == 0 && "floor=10 must have 0 dark-green 0x0020 speckles");
      assert(bleedPct < 2.0 && "floor=10 dim bleed must be < 2.0%");
    }
    if (fl == 14) {
      assert(st.green0020 == 0);
    }
  }
  // Also verify 0x0020 == 0 on worst-case 8 heaviest creatures + 18 Boids
  scene.bioCanvas.setBlackFloor(10);
  scene.renderNative(fb.data(), W, 1.5f, false, 12, 0, false);
  const auto stHeavy = analyzeFrame(fb.data(), N);
  printf("  [8-heavy+18boids] floor=10 -> black=%5d  0x0020=%4d  dimBleed(1..8)=%4d (%.2f%%)\n",
         stHeavy.black0, stHeavy.green0020, stHeavy.dimBleed1to8, 100.0 * stHeavy.dimBleed1to8 / double(N));
  assert(stHeavy.green0020 == 0 && "worst-case scene must also have 0 dark-green 0x0020 speckles");

  // Benchmark Boids rendering + simulation overhead (0 vs 18 boids over 100 frames)
  scene.bioCanvas.setBlackFloor(10);
  auto benchFrames = [&](uint8_t boidCnt) -> double {
    scene.setBoidCount(boidCnt);
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 100; ++i) {
      scene.update(0.02f, false);
      scene.renderNative(fb.data(), W, 1.5f, false, 12, 0, false);
    }
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::micro>(t1 - t0).count() / 100.0;
  };
  const double us0 = benchFrames(0);
  const double us18 = benchFrames(18);
  const double deltaPct = 100.0 * (us18 - us0) / us0;
  printf("  Frame cost (100 samples, -O3 host): 0 boids=%.1f us | 18 boids=%.1f us (delta=%+.1f%%)\n",
         us0, us18, deltaPct);
  printf("  PASS: P1 Pure-Black Bloom & Boids Overhead\n\n");
}

static void testP2SevenDayEcosystem() {
  printf("=== [Gate 2] P2 7-Day Ecosystem Stress & Non-Lethal Invariants ===\n");
  constexpr int kSevenDaysSec = 7 * 86400; // 604,800s

  // Scenario A: Observer mode (7 days)
  {
    EcoLifecycle eco;
    eco.setMode(0);
    for (int s = 0; s < kSevenDaysSec; s += 60) eco.step(60.0f, false, 8);
    for (int i = 0; i < 8; ++i) {
      assert(std::isfinite(eco.fish[i].hunger) && std::isfinite(eco.fish[i].energy));
      assert(eco.fish[i].weakened == 0);
      assert(eco.fish[i].energy >= 0.90f);
    }
    printf("  Scenario A (Observer 7d): 0 NaN, 0 death, 0 weakened, energy=%.3f, algae=%.3f\n",
           eco.fish[0].energy, eco.algae);
  }

  // Scenario B: Keeper + Cleaner + Daily Feeding (7 days)
  {
    EcoLifecycle eco;
    eco.setMode(1);
    float maxAlgae = 0.0f;
    for (int s = 0; s < kSevenDaysSec; s += 60) {
      if (s > 0 && (s % 86400) == 0) eco.onTankFeed(1.0f, 8);
      eco.step(60.0f, true, 8);
      maxAlgae = std::max(maxAlgae, eco.algae);
    }
    for (int i = 0; i < 8; ++i) {
      assert(std::isfinite(eco.fish[i].energy));
      assert(eco.fish[i].weakened == 0);
    }
    assert(maxAlgae < 0.25f);
    printf("  Scenario B (Keeper+Cleaner 7d): 0 NaN, 0 death, 0 weakened, maxAlgae=%.3f, meals=%u\n",
           maxAlgae, eco.meals);
  }

  // Scenario C: Keeper 7-Day Starvation (no cleaner) -> Recovery on Feed
  {
    EcoLifecycle eco;
    eco.setMode(1);
    for (int s = 0; s < kSevenDaysSec; s += 60) eco.step(60.0f, false, 8);
    int weakenedCount = 0;
    float minEnergy = 1.0f;
    for (int i = 0; i < 8; ++i) {
      assert(std::isfinite(eco.fish[i].energy));
      assert(eco.fish[i].energy >= 0.05f && "Non-lethal floor must prevent 0/death");
      if (eco.fish[i].weakened) ++weakenedCount;
      minEnergy = std::min(minEnergy, eco.fish[i].energy);
    }
    assert(weakenedCount == 8 && "7-day starvation must enter weakened state");
    assert(eco.algae > 0.50f && "No cleaner must allow algae growth");

    // Feed 3 times + simulate 1 hour -> recover
    for (int m = 0; m < 3; ++m) eco.onTankFeed(1.0f, 8);
    for (int s = 0; s < 3600; s += 60) eco.step(60.0f, true, 8);
    int stillWeak = 0;
    float minRec = 1.0f;
    for (int i = 0; i < 8; ++i) {
      if (eco.fish[i].weakened) ++stillWeak;
      minRec = std::min(minRec, eco.fish[i].energy);
    }
    assert(stillWeak == 0 && minRec >= 0.35f);
    printf("  Scenario C (Keeper Starvation 7d -> Recovery): minE=%.3f -> recMinE=%.3f, weakened %d->%d, algae=%.3f\n",
           minEnergy, minRec, weakenedCount, stillWeak, eco.algae);
  }

  // Scenario D: 18 Boids 10,000-frame predator scatter stress test
  {
    EcoBoidsSchool boids;
    boids.reset(18, 999);
    int oob = 0, nans = 0;
    for (int f = 0; f < 10000; ++f) {
      BoidThreat th{};
      th.x = 120.0f + 70.0f * std::cos(f * 0.03f);
      th.y = 115.0f + 50.0f * std::sin(f * 0.04f);
      th.radius = 16.0f;
      th.isPredator = true;
      boids.step(0.02f, &th, 1);
      for (uint8_t i = 0; i < boids.count(); ++i) {
        const auto &b = boids.boids[i];
        if (!std::isfinite(b.x) || !std::isfinite(b.y) || !std::isfinite(b.vx) || !std::isfinite(b.vy)) ++nans;
        if (b.x < 11.9f || b.x > 228.1f || b.y < 23.9f || b.y > 206.1f) ++oob;
      }
    }
    assert(nans == 0 && oob == 0);
    printf("  Scenario D (18 Boids x 10,000 frames): NaN=%d, OOB=%d, sizeof(boids)=%zu B\n",
           nans, oob, sizeof(boids.boids));
  }
  printf("  PASS: P2 7-Day Ecosystem & Boids Stress Tests\n\n");
}

static void testP2AtomicStorage() {
  printf("=== [Gate 3] P2 Dual-Slot Atomic CRC32 Persistence (10x Fault Injection) ===\n");
  MemoryEcoBackend mem;
  EcoStorage store(&mem);

  EcoSnapshot snap{};
  initDefaultSnapshot(snap);
  snap.mode = 1;
  snap.boidCount = 18;
  snap.meals = 10;
  snap.algae = 0.25f;
  assert(store.saveAtomic(snap));

  int recovered = 0;
  for (int trial = 0; trial < 10; ++trial) {
    const uint32_t prevSeq = snap.seq;
    const uint32_t prevMeals = snap.meals;
    snap.meals += 5;
    assert(store.saveAtomic(snap));
    // Corrupt the newest slot (alternating A/B)
    // Find whichever slot currently holds snap.seq and inject fault into it
    MemoryEcoBackend::SlotMem *target = nullptr;
    EcoSnapshot sa{}, sb{};
    if (mem.slotA.exists && mem.slotA.len == sizeof(EcoSnapshot)) std::memcpy(&sa, mem.slotA.data, sizeof(sa));
    if (mem.slotB.exists && mem.slotB.len == sizeof(EcoSnapshot)) std::memcpy(&sb, mem.slotB.data, sizeof(sb));
    if (sa.seq == snap.seq) target = &mem.slotA;
    else if (sb.seq == snap.seq) target = &mem.slotB;
    assert(target != nullptr);
    if (trial % 5 == 0) target->len /= 2;                               // Half-written torn file
    else if (trial % 5 == 1) target->data[target->len - 1] ^= 0x55;     // Flipped CRC byte
    else if (trial % 5 == 2) target->data[0] = 'X';                     // Corrupted magic
    else if (trial % 5 == 3) std::memset(target->data, 0, target->len); // Zeroed slot
    else target->data[16] ^= 0xFF;                                      // Payload bit-flip

    EcoSnapshot out{};
    assert(store.load(out));
    assert(out.seq == prevSeq && out.meals == prevMeals);
    snap = out;
    ++recovered;
  }
  assert(recovered == 10);
  printf("  Fault-injected A/B CRC32 recovery: %d/10 lossless\n", recovered);
  printf("  PASS: P2 Dual-Slot Atomic Persistence\n\n");
}

static void testP1P2PeripheralsAndQueue() {
  printf("=== [Gate 4] P1/P2 Display Swap, ThermalWake, AmbientLED, CommandQueue & FrameTiming ===\n");
  // DisplayDriverS3 32-bit byte swap & MADCTL
  uint16_t src[4] = {0x1234, 0xABCD, 0x0020, 0xF800};
  uint16_t dst[4] = {};
  displayS3::swapStripRGB565(dst, src, 4);
  assert(dst[0] == 0x3412 && dst[1] == 0xCDAB && dst[2] == 0x2000 && dst[3] == 0x00F8);
  assert(displayS3::kTotalDmaBytes == 23040);

  // ThermalWakeS3: 5-min boot window -> sleep -> 40-1200ms short press -> 10-min wake -> sleep
  thermalWake::ThermalWakeController tw;
  tw.begin(0, true);
  auto act = tw.step(301000, false, true, true, true);
  assert(act.shouldDisableWifi && tw.isWifiSleeping());
  // Ignore 20ms bounce
  tw.step(302000, true, true, true, true);
  act = tw.step(302020, false, true, true, true);
  assert(!act.shouldEnableWifi && tw.isWifiSleeping());
  // Valid 200ms short press wakes Wi-Fi
  tw.step(303000, true, true, true, true);
  act = tw.step(303200, false, true, true, true);
  assert(act.shouldEnableWifi && !tw.isWifiSleeping());
  // Expire 10-min window -> sleep again
  act = tw.step(303200 + 601000, false, true, true, true);
  assert(act.shouldDisableWifi && tw.isWifiSleeping());

  // AmbientLedS3 off when displaySleeping
  ambientLed::AmbientLedS3 led;
  led.begin();
  ambientLed::AmbientState ls{};
  ls.displaySleeping = true;
  led.update(1000, ls);
  assert(led.lastR() == 0 && led.lastG() == 0 && led.lastB() == 0);

  // CommandQueue 10,000-op SPSC ordering
  coreCmd::CommandQueue<32> q;
  for (int i = 0; i < 10000; ++i) {
    assert(q.push(coreCmd::CoreCommand::makeSetBoidCount(static_cast<uint8_t>(i % 21))));
    coreCmd::CoreCommand c{};
    assert(q.pop(c) && c.u8a == static_cast<uint8_t>(i % 21));
  }

  // FrameTiming P99
  FrameTiming ft;
  for (int i = 0; i < 128; ++i) {
    uint32_t s[10] = {500, 300, 100, 2000, 150, 100, 1500, 50, 200, 4900};
    ft.recordStages(s, (i == 127) ? 20000u : 16000u);
  }
  ft.publish();
  assert(ft.p99Ms >= 16.0f && ft.p99Ms <= 20.1f);
  printf("  DisplaySwap=OK, ThermalWake=OK, AmbientLED=OK, CommandQueue(10k)=OK, FrameTiming(p99=%.2fms)=OK\n",
         ft.p99Ms);
  printf("  PASS: P1/P2 Peripherals & Lock-Free Queue\n\n");
}

} // namespace

int main() {
  testP1BloomAndBoidsOverhead();
  testP2SevenDayEcosystem();
  testP2AtomicStorage();
  testP1P2PeripheralsAndQueue();
  printf("ALL 4 HEADLESS REGRESSION GATES PASSED!\n");
  return 0;
}
