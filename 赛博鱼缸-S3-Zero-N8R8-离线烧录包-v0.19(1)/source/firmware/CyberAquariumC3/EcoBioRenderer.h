#pragma once
// Shared 1:1 Anatomical Neon Renderer + Pure C++ Optimized 60x60 2-Pass Bloom + Pure-Black Gate.
// Zero Arduino dependencies: compiles identically on host PC (g++ -std=c++17) and ESP32-S3 firmware.
// Visual source of truth: studio/engine/{bio-painter.js, bio-anatomy.js, bio-anatomy-catalog.js, species-catalog.js}.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "FastReefMath.h"

#if defined(ESP_PLATFORM) || defined(ARDUINO_ARCH_ESP32)
  #include <esp_attr.h>
  #define ECO_HOT_FN __attribute__((optimize("O3")))
#else
  #define ECO_HOT_FN
#endif

namespace ecoBio {

struct Pt { float x, y; };

// 2x2 Bayer ordered dithering offsets to eliminate 16-bit RGB565 dark halo banding
static constexpr int8_t kBayer2x2[4] = {-2, 1, 2, -1};

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

// ST7789 1.54" IPS full-gamut Green-channel Gamma LUT (64 bytes Flash, zero CPU cost):
// Compensates 6-bit G dominance & cool-green IPS backlight so red/orange stay fiery,
// sakura/purple stay rich neon, and deep blue stays cobalt instead of shifting yellow/cyan/white.
static constexpr uint8_t kGreenCal[64] = {
   0,  0,  0,  1,  1,  1,  2,  2,  3,  3,  4,  4,  5,  5,  6,  7,
   7,  8,  9,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
  22, 23, 24, 26, 27, 28, 29, 31, 32, 33, 35, 36, 37, 39, 40, 42,
  43, 45, 46, 48, 49, 51, 52, 54, 55, 57, 58, 59, 60, 61, 62, 63
};

inline uint16_t cal565(uint16_t c) {
  const uint32_t g = (c >> 5) & 63u;
  return static_cast<uint16_t>((c & 0xF81Fu) | (static_cast<uint32_t>(kGreenCal[g]) << 5));
}

inline uint16_t rgb888to565(int r, int g, int b) {
  r = r < 0 ? 0 : (r > 255 ? 255 : r);
  g = g < 0 ? 0 : (g > 255 ? 255 : g);
  b = b < 0 ? 0 : (b > 255 ? 255 : b);
  return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

inline uint16_t max565(uint16_t a, uint16_t b) {
  const uint32_t r = std::max(a >> 11, b >> 11);
  const uint32_t g = std::max((a >> 5) & 63u, (b >> 5) & 63u);
  const uint32_t bl = std::max(a & 31u, b & 31u);
  return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

inline uint16_t scale565(uint16_t c, uint32_t num8) {
  const uint32_t r = (((c >> 11) & 31u) * num8) >> 8;
  const uint32_t g = (((c >> 5) & 63u) * num8) >> 8;
  const uint32_t b = ((c & 31u) * num8) >> 8;
  return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

inline uint16_t lerp565(uint16_t a, uint16_t b, uint32_t t256) {
  const uint32_t inv = 256u - t256;
  const uint32_t r = (((a >> 11) & 31u) * inv + ((b >> 11) & 31u) * t256) >> 8;
  const uint32_t g = (((a >> 5) & 63u) * inv + ((b >> 5) & 63u) * t256) >> 8;
  const uint32_t bl = ((a & 31u) * inv + (b & 31u) * t256) >> 8;
  return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

// High-contrast neon canvas painter (graded 1.8px outer contour / 1px inner anatomy + 60x60 optical bloom)
class BioCanvas {
 public:
  uint16_t *buf = nullptr;
  int W = 240;

  // Pure-black background gate threshold (0 = legacy Bayer dither, 10 = balanced prism default, 14 = strict dark-room)
  uint8_t blackFloor = 10;

  // Fixed scratch buffers in internal SRAM (zero PSRAM cache misses on Core 1 hot path)
  static inline Pt subPts_[96]{};
  static inline int cuts_[48]{};

  // 30x30 1/8-res RGB888 Bloom buffers (5.4 KB total) + compact 30-row activity masks (240 B) in internal SRAM
  // Saves 16.2 KB internal DMA SRAM while matching ~10-12px optical Gaussian radius via 1-pass [1,2,1]/4 blur.
  static constexpr int kBW = 30;
  static constexpr int kBH = 30;
  static inline uint8_t bloomA_[kBW * kBH * 3]{};
  static inline uint8_t bloomB_[kBW * kBH * 3]{};
  static inline uint32_t rowMaskA_[kBH]{};
  static inline uint32_t rowMaskB_[kBH]{};

  void bind(uint16_t *pixels, int size) { buf = pixels; W = size; }

  void setBlackFloor(uint8_t f) { blackFloor = (f > 32u) ? 32u : f; }

  ECO_HOT_FN inline void putMax(int x, int y, uint16_t c) {
    if (!c || static_cast<unsigned>(x) >= static_cast<unsigned>(W) ||
        static_cast<unsigned>(y) >= static_cast<unsigned>(W)) return;
    uint16_t &p = buf[y * W + x];
    const uint16_t m = max565(p, c);
    if (m != p) p = m;
  }

  inline void putSet(int x, int y, uint16_t c) {
    if (static_cast<unsigned>(x) >= static_cast<unsigned>(W) ||
        static_cast<unsigned>(y) >= static_cast<unsigned>(W)) return;
    buf[y * W + x] = c;
  }

  // Graded subpixel coverage AA stroke:
  // bold=false -> razor-sharp 1px for internal details (gills, stripes, ribs, scutes)
  // bold=true  -> crisp ~1.8px outer silhouette (solid 2px core + subpixel AA shoulder, zero smear)
  ECO_HOT_FN void drawAaSeg(float x0, float y0, float x1, float y1, uint16_t col, float gain,
                            bool whiteCore = false, bool bold = false) {
    if (gain <= 0.02f || !col) return;
    col = cal565(col);
    const uint32_t g256 = static_cast<uint32_t>(clampf(gain, 0.0f, 1.0f) * 256.0f);
    // Subtle 10% highlight lift (never washes red/orange into yellow or pink into white!)
    const uint16_t coreCol = whiteCore ? lerp565(col, 0xFFFF, 26u) : col;
    uint16_t levels[9];
    for (int i = 0; i <= 8; ++i) levels[i] = scale565(coreCol, (g256 * static_cast<uint32_t>(i)) >> 3);

    const bool steep = std::fabs(y1 - y0) > std::fabs(x1 - x0);
    if (steep) { std::swap(x0, y0); std::swap(x1, y1); }
    if (x0 > x1) { std::swap(x0, x1); std::swap(y0, y1); }

    const int major = static_cast<int>(std::lround(x0 * 256.0f));
    const int run = static_cast<int>(std::lround(x1 * 256.0f)) - major;
    const int minor = static_cast<int>(std::lround(y0 * 256.0f));
    const int rise = static_cast<int>(std::lround(y1 * 256.0f)) - minor;
    const int start = (major + 128) >> 8;
    const int end = (major + run + 128) >> 8;
    const int slope = run ? (rise * 256) / run : 0;
    int frac = minor + ((start * 256 - major) * slope) / 256;

    if (bold) {
      for (int cIdx = start; cIdx <= end; ++cIdx) {
        const int row = frac >> 8;
        const int cov = std::min(8, ((frac & 255) + 16) >> 5);
        const int cHi = std::min(8, 10 - cov);
        const int cLo = std::min(8, 2 + cov);
        const int sHi = (8 - cov) >> 2; // subtle 0..2 AA shoulder
        const int sLo = cov >> 2;
        if (steep) {
          if (sHi) putMax(row - 1, cIdx, levels[sHi]);
          putMax(row,     cIdx, levels[cHi]);
          putMax(row + 1, cIdx, levels[cLo]);
          if (sLo) putMax(row + 2, cIdx, levels[sLo]);
        } else {
          if (sHi) putMax(cIdx, row - 1, levels[sHi]);
          putMax(cIdx, row,     levels[cHi]);
          putMax(cIdx, row + 1, levels[cLo]);
          if (sLo) putMax(cIdx, row + 2, levels[sLo]);
        }
        frac += slope;
      }
    } else {
      for (int cIdx = start; cIdx <= end; ++cIdx) {
        const int row = frac >> 8;
        const int cov = std::min(8, ((frac & 255) + 16) >> 5);
        if (steep) {
          putMax(row,     cIdx, levels[8 - cov]);
          putMax(row + 1, cIdx, levels[cov]);
        } else {
          putMax(cIdx, row,     levels[8 - cov]);
          putMax(cIdx, row + 1, levels[cov]);
        }
        frac += slope;
      }
    }
  }

  // Lightweight 2-segment wagging neon boid stroke (head -> mid -> tail) for P2 schooling fish
  ECO_HOT_FN void drawBoidStroke(float hx, float hy, float mx, float my, float tx, float ty,
                                 uint16_t headCol, uint16_t tailCol, float gain = 0.92f) {
    drawAaSeg(hx, hy, mx, my, headCol, gain, true, true);
    drawAaSeg(mx, my, tx, ty, tailCol, gain * 0.82f, false, false);
    putMax(static_cast<int>(std::lround(hx)), static_cast<int>(std::lround(hy)), cal565(headCol));
  }

  // 2-segment quadratic midpoint Bezier subdivision (matches Canvas2D quadraticCurveTo)
  int subdivideQuad(const Pt *in, int n, bool closed) {
    if (n < 3) {
      for (int i = 0; i < n; ++i) subPts_[i] = in[i];
      return n;
    }
    int outN = 0;
    if (closed) {
      if (n > 3 && std::fabs(in[0].x - in[n - 1].x) < 0.2f && std::fabs(in[0].y - in[n - 1].y) < 0.2f) --n;
      for (int i = 0; i < n && outN + 2 <= 96; ++i) {
        const Pt p0 = in[(i + n - 1) % n], p1 = in[i], p2 = in[(i + 1) % n];
        const Pt m0{(p0.x + p1.x) * 0.5f, (p0.y + p1.y) * 0.5f};
        const Pt m1{(p1.x + p2.x) * 0.5f, (p1.y + p2.y) * 0.5f};
        subPts_[outN++] = m0;
        subPts_[outN++] = {0.25f * m0.x + 0.5f * p1.x + 0.25f * m1.x,
                           0.25f * m0.y + 0.5f * p1.y + 0.25f * m1.y};
      }
    } else {
      subPts_[outN++] = in[0];
      for (int i = 1; i < n - 1 && outN + 2 <= 96; ++i) {
        const Pt m0 = (i == 1) ? in[0] : Pt{(in[i - 1].x + in[i].x) * 0.5f, (in[i - 1].y + in[i].y) * 0.5f};
        const Pt m1 = (i == n - 2) ? in[n - 1] : Pt{(in[i].x + in[i + 1].x) * 0.5f, (in[i].y + in[i + 1].y) * 0.5f};
        subPts_[outN++] = {0.25f * m0.x + 0.5f * in[i].x + 0.25f * m1.x,
                           0.25f * m0.y + 0.5f * in[i].y + 0.25f * m1.y};
        subPts_[outN++] = m1;
      }
      if (outN < 96) subPts_[outN++] = in[n - 1];
    }
    return outN;
  }

  // 3-zone Cylindrical 3D Dorsal-to-Ventral Gradient Scanline Fill:
  // Top 0..28%: luminous dorsal highlight -> Mid 28..65%: rich saturated body -> Bottom 65..100%: deep shadowed belly
  ECO_HOT_FN void fillDorsalGrad(const Pt *pts, int n, uint16_t topCol, uint16_t botCol, uint32_t alpha256) {
    if (n < 3 || alpha256 < 4) return;
    topCol = cal565(topCol);
    botCol = cal565(botCol);
    const uint16_t hiTop = lerp565(topCol, 0xFFFF, 34u);
    const uint16_t deepBot = scale565(botCol, 108u);
    int minY = W, maxY = 0;
    for (int i = 0; i < n; ++i) {
      const int iy = static_cast<int>(pts[i].y);
      if (iy < minY) minY = iy;
      if (iy > maxY) maxY = iy;
    }
    minY = std::max(0, minY);
    maxY = std::min(W - 1, maxY);
    const int span = std::max(1, maxY - minY);
    for (int y = minY; y <= maxY; ++y) {
      const uint32_t t256 = static_cast<uint32_t>((y - minY) * 256 / span);
      uint16_t gradC;
      if (t256 < 72u) {
        gradC = lerp565(hiTop, topCol, (t256 * 256u) / 72u);
      } else {
        gradC = lerp565(topCol, deepBot, ((t256 - 72u) * 256u) / 184u);
      }
      const uint16_t rowC = scale565(gradC, alpha256);
      if (!rowC) continue;
      const float fy = static_cast<float>(y) + 0.5f;
      int cnt = 0;
      for (int i = 0, j = n - 1; i < n; j = i++) {
        if ((pts[j].y > fy) != (pts[i].y > fy)) {
          if (cnt < 48) cuts_[cnt++] = static_cast<int>(pts[j].x + (fy - pts[j].y) * (pts[i].x - pts[j].x) / (pts[i].y - pts[j].y));
        }
      }
      std::sort(cuts_, cuts_ + cnt);
      uint16_t *row = buf + y * W;
      for (int i = 0; i + 1 < cnt; i += 2) {
        const int x0 = std::max(0, cuts_[i]), x1 = std::min(W - 1, cuts_[i + 1]);
        for (int x = x0; x <= x1; ++x) row[x] = max565(row[x], rowC);
      }
    }
  }

  // Smooth curve stroke (+ optional dorsal gradient fill, subtle bright core, & bold outer silhouette)
  void drawSmoothStroke(const Pt *pts, int n, uint16_t col, float gain,
                        bool closed = false, bool fill = false, uint16_t fillBotCol = 0,
                        uint32_t fillAlpha256 = 56, bool whiteCore = false, bool bold = false) {
    if (n < 2 || gain <= 0.02f) return;
    const int sn = (n >= 3) ? subdivideQuad(pts, n, closed) : n;
    const Pt *p = (n >= 3) ? subPts_ : pts;
    if (fill && sn >= 3) {
      fillDorsalGrad(p, sn, col, fillBotCol ? fillBotCol : col, fillAlpha256);
    }
    for (int i = 1; i < sn; ++i) {
      drawAaSeg(p[i - 1].x, p[i - 1].y, p[i].x, p[i].y, col, gain, whiteCore, bold);
    }
    if (closed && sn >= 3) {
      drawAaSeg(p[sn - 1].x, p[sn - 1].y, p[0].x, p[0].y, col, gain, whiteCore, bold);
    }
  }

  // Direct polyline stroke (for pre-sampled dense 3D curves like Classic Ray & Sea Turtle)
  void drawPolyStroke(const Pt *pts, int n, uint16_t col, float gain,
                      bool closed = false, bool fill = false, uint16_t fillBotCol = 0,
                      uint32_t fillAlpha256 = 52, bool whiteCore = false, bool bold = false) {
    if (n < 2 || gain <= 0.02f) return;
    if (fill && n >= 3) {
      fillDorsalGrad(pts, n, col, fillBotCol ? fillBotCol : col, fillAlpha256);
    }
    for (int i = 1; i < n; ++i) {
      drawAaSeg(pts[i - 1].x, pts[i - 1].y, pts[i].x, pts[i].y, col, gain, whiteCore, bold);
    }
    if (closed && n >= 3) {
      drawAaSeg(pts[n - 1].x, pts[n - 1].y, pts[0].x, pts[0].y, col, gain, whiteCore, bold);
    }
  }

  // Anatomical Eye (exact port of bio-painter.js drawAnatomicalEye):
  // Dark sclera backing (#040911) -> neon iris ring -> dark pupil -> crisp white catchlight!
  void drawAnatomicalEye(float cx, float cy, float r, float gazeX, uint16_t irisCol) {
    irisCol = cal565(irisCol);
    const int ir = std::max(2, static_cast<int>(std::lround(r * 1.15f)));
    const int icx = static_cast<int>(std::lround(cx));
    const int icy = static_cast<int>(std::lround(cy));
    const int r2 = ir * ir;
    const int inner2 = (ir - 1) * (ir - 1);
    for (int dy = -ir; dy <= ir; ++dy) {
      for (int dx = -ir; dx <= ir; ++dx) {
        const int d2 = dx * dx + dy * dy;
        if (d2 <= r2) putSet(icx + dx, icy + dy, 0x0042);
        if (d2 >= inner2 && d2 <= r2) putMax(icx + dx, icy + dy, irisCol);
      }
    }
    const int gx = (gazeX >= 0) ? 1 : -1;
    putSet(icx + gx, icy - 1, 0xFFFF);
  }

  void drawGlowDot(int cx, int cy, uint16_t col) {
    col = cal565(col);
    const uint16_t halo = scale565(col, 95);
    putMax(cx, cy, col);
    putMax(cx - 1, cy, halo); putMax(cx + 1, cy, halo);
    putMax(cx, cy - 1, halo); putMax(cx, cy + 1, halo);
  }

  // Pure C++ Optimized 1/4-resolution (60x60) 2-Pass Separable Box Bloom:
  //   Stage 1: 32-bit packed unrolled 4x4 downsample with row/tile activity mask
  //   Stage 2: Branchless 2-pass separable [1,2,1]/4 box blur with empty-row skip
  //   Stage 3: Tile-corner premultiplied incremental bilinear upsample (zero inner multiplies)
  //            + Pure-Black Gate on dst==0x0000 fast path (eliminates 0x0020 speckles when floor>=10)
  ECO_HOT_FN __attribute__((always_inline)) static inline void addBloomPixelFast(uint16_t &dstRef, int r, int g, int b, int floorVal, int bayerD) {
    const uint16_t dst = dstRef;
    if (dst == 0x0000) {
      if (floorVal > 0) {
        const int maxC = (r > g) ? ((r > b) ? r : b) : ((g > b) ? g : b);
        if (maxC < floorVal) return;
        dstRef = static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
      } else {
        const int nr = (r + bayerD > 255) ? 255 : (r + bayerD);
        const int ng = (g + bayerD > 255) ? 255 : (g + bayerD);
        const int nb = (b + bayerD > 255) ? 255 : (b + bayerD);
        dstRef = static_cast<uint16_t>(((nr & 0xF8) << 8) | ((ng & 0xFC) << 3) | (nb >> 3));
      }
    } else {
      int nr = (((dst >> 11) & 31) << 3) + r;
      int ng = (((dst >> 5) & 63) << 2) + g;
      int nb = ((dst & 31) << 3) + b;
      if (nr > 255) nr = 255;
      if (ng > 255) ng = 255;
      if (nb > 255) nb = 255;
      dstRef = static_cast<uint16_t>(((nr & 0xF8) << 8) | ((ng & 0xFC) << 3) | (nb >> 3));
    }
  }

  ECO_HOT_FN __attribute__((always_inline)) static inline void applyBloomQuad2x2(uint16_t *row0, uint16_t *row1, int r, int g, int b, int floorVal) {
    if ((r | g | b) < 4) return;
    uint32_t w0, w1;
    std::memcpy(&w0, row0, 4);
    std::memcpy(&w1, row1, 4);
    if ((w0 | w1) == 0u) {
      if (floorVal > 0) {
        const int maxC = (r > g) ? ((r > b) ? r : b) : ((g > b) ? g : b);
        if (maxC < floorVal) return;
        const uint16_t px = static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
        const uint32_t pair = static_cast<uint32_t>(px) | (static_cast<uint32_t>(px) << 16);
        std::memcpy(row0, &pair, 4);
        std::memcpy(row1, &pair, 4);
      } else {
        addBloomPixelFast(row0[0], r, g, b, 0, kBayer2x2[0]);
        addBloomPixelFast(row0[1], r, g, b, 0, kBayer2x2[1]);
        addBloomPixelFast(row1[0], r, g, b, 0, kBayer2x2[2]);
        addBloomPixelFast(row1[1], r, g, b, 0, kBayer2x2[3]);
      }
      return;
    }
    if (floorVal > 0) {
      addBloomPixelFast(row0[0], r, g, b, floorVal, 0);
      addBloomPixelFast(row0[1], r, g, b, floorVal, 0);
      addBloomPixelFast(row1[0], r, g, b, floorVal, 0);
      addBloomPixelFast(row1[1], r, g, b, floorVal, 0);
    } else {
      addBloomPixelFast(row0[0], r, g, b, 0, kBayer2x2[0]);
      addBloomPixelFast(row0[1], r, g, b, 0, kBayer2x2[1]);
      addBloomPixelFast(row1[0], r, g, b, 0, kBayer2x2[2]);
      addBloomPixelFast(row1[1], r, g, b, 0, kBayer2x2[3]);
    }
  }

  ECO_HOT_FN void applyBloom60(float bloomGain = 0.58f, uint8_t floorOverride = 255) {
    if (W != 240 || !buf) return;
    const int floorVal = (floorOverride != 255u) ? static_cast<int>(floorOverride) : static_cast<int>(blackFloor);

    // Stage 1: Fast 8x8 Downsample (240x240 -> 30x30) via 8-pixel strided sampling (2 rows x 4 pixels per 8x8 tile)
    // Reading rows y+2 and y+6 at columns x+0,2,4,6 captures all 1-2px neon strokes with 8x less memory traffic.
    for (int by = 0; by < kBH; ++by) {
      const uint16_t *rowBase = buf + ((by << 3) + 2) * 240;
      uint8_t *dstRow = bloomA_ + by * (kBW * 3);
      uint32_t rMask = 0;
      for (int bx = 0; bx < kBW; ++bx) {
        const uint16_t *p = rowBase + (bx << 3);
        uint32_t rb = 0;
        uint32_t gs = 0;
        uint32_t w0, w1, w2, w3;

        // Row y+2: exact unbiased 4-pixel strided sample (cols 0, 2, 4, 6)
        std::memcpy(&w0, p, 4);
        std::memcpy(&w1, p + 2, 4);
        std::memcpy(&w2, p + 4, 4);
        std::memcpy(&w3, p + 6, 4);
        if ((w0 | w1 | w2 | w3) & 0xFFFFu) {
          const uint32_t c0 = w0 & 0xFFFFu, c1 = w1 & 0xFFFFu, c2 = w2 & 0xFFFFu, c3 = w3 & 0xFFFFu;
          rb += (c0 & 0xF81Fu) + (c1 & 0xF81Fu) + (c2 & 0xF81Fu) + (c3 & 0xF81Fu);
          gs += (c0 & 0x07E0u) + (c1 & 0x07E0u) + (c2 & 0x07E0u) + (c3 & 0x07E0u);
        }

        // Row y+6: exact unbiased 4-pixel strided sample (cols 1, 3, 5, 7)
        p += 4 * 240;
        std::memcpy(&w0, p, 4);
        std::memcpy(&w1, p + 2, 4);
        std::memcpy(&w2, p + 4, 4);
        std::memcpy(&w3, p + 6, 4);
        if ((w0 | w1 | w2 | w3) >> 16) {
          const uint32_t c0 = w0 >> 16, c1 = w1 >> 16, c2 = w2 >> 16, c3 = w3 >> 16;
          rb += (c0 & 0xF81Fu) + (c1 & 0xF81Fu) + (c2 & 0xF81Fu) + (c3 & 0xF81Fu);
          gs += (c0 & 0x07E0u) + (c1 & 0x07E0u) + (c2 & 0x07E0u) + (c3 & 0x07E0u);
        }

        uint8_t *d = dstRow + bx * 3;
        if (rb | gs) {
          d[0] = static_cast<uint8_t>(rb >> 11);
          d[1] = static_cast<uint8_t>(gs >> 6);
          d[2] = static_cast<uint8_t>(rb & 0xFFu);
          rMask |= (uint32_t{1} << bx);
        } else {
          d[0] = 0;
          d[1] = 0;
          d[2] = 0;
        }
      }
      rowMaskA_[by] = rMask;
    }

    // Stage 2: Single separable 3-tap [1,2,1]/4 pass on 30x30 (~10-12px optical Gaussian radius on 240x240)
    static constexpr int kRowBytes = kBW * 3;
    static constexpr uint32_t kFullMask = (uint32_t{1} << kBW) - 1u;
    for (int y = 0; y < kBH; ++y) {
      const uint32_t m = rowMaskA_[y];
      uint8_t *b = bloomB_ + y * kRowBytes;
      if (!m) {
        std::memset(b, 0, kRowBytes);
        rowMaskB_[y] = 0;
        continue;
      }
      const uint8_t *a = bloomA_ + y * kRowBytes;
      b[0] = static_cast<uint8_t>((a[0] * 7u + a[3]) >> 3);
      b[1] = static_cast<uint8_t>((a[1] * 7u + a[4]) >> 3);
      b[2] = static_cast<uint8_t>((a[2] * 7u + a[5]) >> 3);
      for (int k = 3; k < kRowBytes - 3; ++k) {
        b[k] = static_cast<uint8_t>((a[k - 3] + static_cast<uint32_t>(a[k]) * 6u + a[k + 3]) >> 3);
      }
      const int last = kRowBytes - 3;
      b[last]     = static_cast<uint8_t>((a[last - 3] + a[last] * 7u) >> 3);
      b[last + 1] = static_cast<uint8_t>((a[last - 2] + a[last + 1] * 7u) >> 3);
      b[last + 2] = static_cast<uint8_t>((a[last - 1] + a[last + 2] * 7u) >> 3);
      rowMaskB_[y] = (m | (m << 1) | (m >> 1)) & kFullMask;
    }

    {
      const uint32_t m = rowMaskB_[0] | rowMaskB_[1];
      rowMaskA_[0] = m;
      uint8_t *a = bloomA_;
      if (!m) {
        std::memset(a, 0, kRowBytes);
      } else {
        const uint8_t *bm = bloomB_;
        const uint8_t *bb = bloomB_ + kRowBytes;
        for (int k = 0; k < kRowBytes; ++k) {
          a[k] = static_cast<uint8_t>((bm[k] * 7u + bb[k]) >> 3);
        }
      }
    }
    for (int y = 1; y < kBH - 1; ++y) {
      const uint32_t m = rowMaskB_[y - 1] | rowMaskB_[y] | rowMaskB_[y + 1];
      rowMaskA_[y] = m;
      uint8_t *a = bloomA_ + y * kRowBytes;
      if (!m) {
        std::memset(a, 0, kRowBytes);
        continue;
      }
      const uint8_t *bt = bloomB_ + (y - 1) * kRowBytes;
      const uint8_t *bm = bloomB_ + y * kRowBytes;
      const uint8_t *bb = bloomB_ + (y + 1) * kRowBytes;
      for (int k = 0; k < kRowBytes; ++k) {
        a[k] = static_cast<uint8_t>((bt[k] + static_cast<uint32_t>(bm[k]) * 6u + bb[k]) >> 3);
      }
    }
    {
      const int y = kBH - 1;
      const uint32_t m = rowMaskB_[y - 1] | rowMaskB_[y];
      rowMaskA_[y] = m;
      uint8_t *a = bloomA_ + y * kRowBytes;
      if (!m) {
        std::memset(a, 0, kRowBytes);
      } else {
        const uint8_t *bt = bloomB_ + (y - 1) * kRowBytes;
        const uint8_t *bm = bloomB_ + y * kRowBytes;
        for (int k = 0; k < kRowBytes; ++k) {
          a[k] = static_cast<uint8_t>((bt[k] + bm[k] * 7u) >> 3);
        }
      }
    }

    // Stage 3: Active-Tile-Skip + 4x4 Bilinear 2x2-Quad Upsample (8x8 tile -> 16 smooth 2x2 quads)
    // Pure-black quads write 2x 32-bit pairs in 2 stores; zero multiplies in inner loop.
    const int g256 = static_cast<int>(bloomGain * 256.0f);
    for (int by = 0; by < kBH; ++by) {
      const int by1 = (by < kBH - 1) ? by + 1 : kBH - 1;
      const uint32_t bandMask = rowMaskA_[by] | rowMaskA_[by1];
      if (!bandMask) continue;

      const uint8_t *row0 = bloomA_ + by * kRowBytes;
      const uint8_t *row1 = bloomA_ + by1 * kRowBytes;
      const int yBase = by << 3;

      for (int bx = 0; bx < kBW; ++bx) {
        if (!((bandMask >> bx) & 3u)) continue;
        const int bx1 = (bx < kBW - 1) ? bx + 1 : kBW - 1;

        const uint8_t *p00 = row0 + bx * 3;
        const uint8_t *p10 = row0 + bx1 * 3;
        const uint8_t *p01 = row1 + bx * 3;
        const uint8_t *p11 = row1 + bx1 * 3;
        if ((p00[0] | p00[1] | p00[2] |
             p10[0] | p10[1] | p10[2] |
             p01[0] | p01[1] | p01[2] |
             p11[0] | p11[1] | p11[2]) < 4) continue;

        const int r00 = (p00[0] * g256) >> 6, g00 = (p00[1] * g256) >> 6, b00 = (p00[2] * g256) >> 6;
        const int r10 = (p10[0] * g256) >> 6, g10 = (p10[1] * g256) >> 6, b10 = (p10[2] * g256) >> 6;
        const int r01 = (p01[0] * g256) >> 6, g01 = (p01[1] * g256) >> 6, b01 = (p01[2] * g256) >> 6;
        const int r11 = (p11[0] * g256) >> 6, g11 = (p11[1] * g256) >> 6, b11 = (p11[2] * g256) >> 6;

        // 4 vertical steps (qy = 0..3) x 4 horizontal steps (qx = 0..3), each step covers a 2x2 pixel quad
        int rL = r00 << 2, gL = g00 << 2, bL = b00 << 2;
        const int drL = r01 - r00, dgL = g01 - g00, dbL = b01 - b00;
        int drX = r10 - r00, dgX = g10 - g00, dbX = b10 - b00;
        const int ddrX = (r11 - r10 - r01 + r00) >> 2;
        const int ddgX = (g11 - g10 - g01 + g00) >> 2;
        const int ddbX = (b11 - b10 - b01 + b00) >> 2;

        uint16_t *tileRow = buf + yBase * 240 + (bx << 3);
        for (int qy = 0; qy < 4; ++qy) {
          int curR = rL, curG = gL, curB = bL;
          uint16_t *rA = tileRow;
          uint16_t *rB = tileRow + 240;
          for (int qx = 0; qx < 4; ++qx) {
            applyBloomQuad2x2(rA + (qx << 1), rB + (qx << 1), curR >> 4, curG >> 4, curB >> 4, floorVal);
            curR += drX;
            curG += dgX;
            curB += dbX;
          }
          rL += drL; gL += dgL; bL += dbL;
          drX += ddrX; dgX += ddgX; dbX += ddbX;
          tileRow += 480;
        }
      }
    }
  }
};

// Anatomical Creature Renderer (1:1 port of bio-anatomy.js + bio-anatomy-catalog.js + species-catalog.js)
// Projector callback: Pt project(float lx, float ly, float wallOffset)
// For 3D gliders (ClassicRay=8, MantaRay=9, SeaTurtle=12):
//   wallOffset in [-400..400] -> local Z + automatic wing flap
//   wallOffset > 400          -> rigid explicit local Z = (wallOffset - 1000.0f) without auto wing flap
template <typename ProjFn>
inline void drawAnatomicalFish(BioCanvas &cv, int shapeId, uint16_t c1, uint16_t c2, uint16_t ca,
                               float phase, float gillPhase, float pecPhase, float scale,
                               float dir, float depthFade, bool turning, ProjFn &&project) {
  const float gillOpen = 0.5f + 0.5f * reef::fastSin(gillPhase);
  const float pecSwing = reef::fastSin(pecPhase) * 9.0f;
  const float finFlut = reef::fastSin(phase * 1.1f - 1.1f) * 3.5f;
  const float halfThick = 11.0f * scale;
  // Persistent subtle 3D offset even during straight cruise so fish always show cylindrical depth!
  const float backWall = turning ? -halfThick : -halfThick * 0.65f;
  const float sh = turning ? halfThick * 0.55f : halfThick * 0.25f;

  auto mapPts = [&](const Pt *src, int n, Pt *dst, float wall) {
    for (int i = 0; i < n; ++i) dst[i] = project(src[i].x, src[i].y, wall);
  };
  Pt tmp[28];

  // shapeId matches ecoReef::BodyShape:
  // 0=Clown, 1=Angel, 2=Tang, 3=Betta, 4=Tetra, 5=Goldfish, 6=Lion, 7=Puffer,
  // 8=ClassicRay, 9=MantaRay, 10=WhaleShark, 11=Arowana, 12=SeaTurtle,
  // 13=NeonShark, 14=Barracuda, 15=MorayEel, 16=Seahorse
  if (shapeId == 0) { // Clownfish (1:1 bio-anatomy.js)
    static constexpr Pt kBody[13] = {
      {82,1},{64,-24},{20,-34},{-30,-26},{-62,-11},{-94,-25},{-83,0},{-94,25},{-62,11},{-30,26},{20,34},{64,24},{82,1}
    };
    const Pt dorsal[4] = {{34,-31},{14,-49 + finFlut * 0.4f},{-18,-47 + finFlut * 0.65f},{-44,-24}};
    const Pt pelvic[4] = {{18,31},{4,45 - finFlut * 0.35f},{-18,39},{-24,26}};
    const Pt farPec[3] = {{26,10},{12,24 - pecSwing * 0.5f},{6,14}};
    mapPts(kBody, 13, tmp, backWall); cv.drawSmoothStroke(tmp, 13, c1, (turning ? 0.40f : 0.26f) * depthFade, true);
    mapPts(farPec, 3, tmp, backWall * 1.1f); cv.drawSmoothStroke(tmp, 3, c1, 0.38f * depthFade, true);
    mapPts(dorsal, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, ca, 0.86f * depthFade, false, true, c1, 44, false, true);
    mapPts(pelvic, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, ca, 0.78f * depthFade, false, true, c1, 38);
    mapPts(kBody, 13, tmp, sh); cv.drawSmoothStroke(tmp, 13, c1, 0.98f * depthFade, true, true, 0x9141, 68, true, true);
    // Dorsal 3D specular highlight ridge
    const Pt spec[3] = {{54,-19},{18,-27},{-24,-20}};
    mapPts(spec, 3, tmp, sh + 0.5f); cv.drawSmoothStroke(tmp, 3, ca, 0.46f * depthFade);
    // 3 iconic curved luminous white bands
    const Pt b1[3] = {{42,-26},{35,0},{42,26}};
    const Pt b2[3] = {{4,-33},{-4,0},{4,33}};
    const Pt b3[3] = {{-44,-20},{-49,0},{-44,20}};
    mapPts(b1, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, 0xE7FF, 0.92f * depthFade, false, false, 0, 0, false, true);
    mapPts(b2, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, 0xE7FF, 0.92f * depthFade, false, false, 0, 0, false, true);
    mapPts(b3, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, 0xE7FF, 0.86f * depthFade);
    // Breathing operculum + foreground pectoral fin + anatomical eye
    const Pt gill[3] = {{51,-16},{45.5f - gillOpen * 4.5f,0},{50,16}};
    mapPts(gill, 3, tmp, sh + 0.8f); cv.drawSmoothStroke(tmp, 3, 0xFED5, (0.55f + gillOpen * 0.3f) * depthFade);
    const Pt pec[4] = {{30,8},{16,22 + pecSwing * 0.8f},{6,14 + pecSwing * 0.55f},{24,10}};
    mapPts(pec, 4, tmp, sh + 1.0f); cv.drawSmoothStroke(tmp, 4, ca, 0.80f * depthFade, true, true, c1, 46);
    const Pt eye = project(58, -7.5f, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(5.2f * scale, 1.8f, 3.2f), dir, 0xFE8F);
    return;
  }

  if (shapeId == 1) { // Angelfish (1:1 bio-anatomy-catalog.js)
    const Pt body[13] = {
      {80,0},{52,-28},{8,-56},{-42,-68 + finFlut * 0.6f},{-34,-24},{-86,-30},{-72,0},
      {-86,30},{-34,24},{-42,68 - finFlut * 0.6f},{8,56},{52,28},{80,0}
    };
    mapPts(body, 13, tmp, backWall); cv.drawSmoothStroke(tmp, 13, c1, (turning ? 0.40f : 0.25f) * depthFade, true);
    mapPts(body, 13, tmp, sh); cv.drawSmoothStroke(tmp, 13, c1, 0.98f * depthFade, true, true, 0x11ED, 66, true, true);
    const Pt bar1[3] = {{34,-34},{26,0},{34,34}};
    const Pt bar2[3] = {{-4,-50},{-12,0},{-4,50}};
    const Pt fil[3] = {{32,32},{18,58 + finFlut * 0.5f},{-8,74 + finFlut}};
    mapPts(bar1, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, ca, 0.88f * depthFade);
    mapPts(bar2, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, c2, 0.92f * depthFade, false, false, 0, 0, true);
    mapPts(fil, 3, tmp, sh + 0.7f); cv.drawSmoothStroke(tmp, 3, c2, 0.82f * depthFade);
    const Pt gill[3] = {{46,-15},{40 - gillOpen * 4.5f,0},{45,15}};
    mapPts(gill, 3, tmp, sh + 0.8f); cv.drawSmoothStroke(tmp, 3, ca, (0.58f + gillOpen * 0.3f) * depthFade);
    const Pt pec[4] = {{30,6},{14,20 + pecSwing * 0.7f},{6,10 + pecSwing * 0.5f},{22,3}};
    mapPts(pec, 4, tmp, sh + 1.0f); cv.drawSmoothStroke(tmp, 4, c2, 0.78f * depthFade, true, true, c1, 42);
    const Pt eye = project(56, -7, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.8f * scale, 1.8f, 3.0f), dir, c2);
    return;
  }

  if (shapeId == 2) { // Blue Tang / Yellow Tang (added sweeping dorsal & anal fin crests!)
    static constexpr Pt kBody[13] = {
      {86,2},{60,-30},{10,-41},{-45,-27},{-62,-10},{-96,-27},{-80,0},{-96,27},{-62,10},{-45,27},{10,39},{60,27},{86,2}
    };
    const Pt dorsal[4] = {{44,-33},{10,-52 + finFlut * 0.45f},{-34,-44 + finFlut * 0.6f},{-52,-20}};
    const Pt anal[4]   = {{26,34},{-8,49 - finFlut * 0.45f},{-42,40 - finFlut * 0.55f},{-54,18}};
    const Pt ribbon[4] = {{48,-12},{6,-20},{-40,-10},{-58,0}};
    const Pt wedge[5]  = {{-62,-9},{-94,-25},{-81,0},{-94,25},{-62,9}};
    mapPts(kBody, 13, tmp, backWall); cv.drawSmoothStroke(tmp, 13, c1, (turning ? 0.40f : 0.25f) * depthFade, true);
    mapPts(dorsal, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, ca, 0.80f * depthFade, false, true, c1, 38);
    mapPts(anal, 4, tmp, sh);   cv.drawSmoothStroke(tmp, 4, ca, 0.76f * depthFade, false, true, c1, 36);
    mapPts(kBody, 13, tmp, sh); cv.drawSmoothStroke(tmp, 13, c1, 0.98f * depthFade, true, true, 0x08CE, 68, true, true);
    mapPts(wedge, 5, tmp, sh + 0.5f); cv.drawSmoothStroke(tmp, 5, c2, 0.94f * depthFade, true, true, c2, 74, true);
    mapPts(ribbon, 4, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 4, ca, 0.90f * depthFade);
    const Pt gill[3] = {{50,-14},{44 - gillOpen * 4.0f,0},{49,14}};
    mapPts(gill, 3, tmp, sh + 0.8f); cv.drawSmoothStroke(tmp, 3, ca, 0.68f * depthFade);
    const Pt pec[4] = {{32,6},{16,22 + pecSwing * 0.7f},{8,12 + pecSwing * 0.4f},{24,4}};
    mapPts(pec, 4, tmp, sh + 1.0f); cv.drawSmoothStroke(tmp, 4, c2, 0.78f * depthFade, true, true, c1, 42);
    const Pt eye = project(62, -7, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.6f * scale, 1.8f, 3.0f), dir, c2);
    return;
  }

  if (shapeId == 3) { // Betta Neon (sleek iridescent torso + flaring vertical veil curtains + 5-ray silk tail)
    const float wv = reef::fastSin(phase * 0.9f - 1.2f) * 5.0f;
    const Pt veil[7] = {
      {-42,-12},{-76,-50 + wv * 0.6f},{-108,-24 + wv},{-102,wv * 0.5f},{-108,28 - wv * 0.8f},{-76,50 - wv * 0.5f},{-42,12}
    };
    mapPts(veil, 7, tmp, sh); cv.drawSmoothStroke(tmp, 7, c2, 0.86f * depthFade, true, true, ca, 48, true, true);
    static constexpr float rayY[5] = {-28, -14, 0, 14, 28};
    for (int r = 0; r < 5; ++r) {
      const float rWv = reef::fastSin(phase * 1.2f - r * 0.55f) * 4.5f;
      const Pt ray[3] = {{-42, rayY[r] * 0.25f}, {-74, rayY[r] * 0.82f + rWv * 0.5f}, {-104, rayY[r] + rWv}};
      mapPts(ray, 3, tmp, sh + 0.3f); cv.drawSmoothStroke(tmp, 3, (r & 1) ? c1 : ca, 0.74f * depthFade);
    }
    const Pt dorsal[5] = {{30,-20},{6,-56 + wv * 0.45f},{-34,-58 + wv * 0.8f},{-54,-28 + wv},{-42,-11}};
    const Pt anal[5]   = {{24,20},{-2,56 - wv * 0.4f},{-42,54 - wv * 0.8f},{-54,24 - wv},{-42,11}};
    mapPts(dorsal, 5, tmp, sh); cv.drawSmoothStroke(tmp, 5, c2, 0.84f * depthFade, false, true, ca, 40, false, true);
    mapPts(anal, 5, tmp, sh);   cv.drawSmoothStroke(tmp, 5, c1, 0.84f * depthFade, false, true, ca, 40, false, true);
    static constexpr Pt kBody[8] = {{78,0},{52,-19},{6,-22},{-44,-11},{-44,11},{6,22},{52,19},{78,0}};
    mapPts(kBody, 8, tmp, backWall); cv.drawSmoothStroke(tmp, 8, c1, (turning ? 0.38f : 0.24f) * depthFade, true);
    mapPts(kBody, 8, tmp, sh); cv.drawSmoothStroke(tmp, 8, c1, 0.98f * depthFade, true, true, 0x38EE, 70, true, true);
    const Pt sheen[3] = {{56,-4},{14,-6},{-36,-2}};
    mapPts(sheen, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, ca, 0.70f * depthFade);
    const Pt gill[3] = {{48,-12},{41 - gillOpen * 5.0f,0},{46,12}};
    mapPts(gill, 3, tmp, sh + 0.9f); cv.drawSmoothStroke(tmp, 3, 0xFCBD, 0.74f * depthFade);
    const Pt pec[4] = {{34,6},{20,22 + pecSwing * 0.8f},{8,14 + pecSwing},{24,4}};
    mapPts(pec, 4, tmp, sh + 1.1f); cv.drawSmoothStroke(tmp, 4, ca, 0.78f * depthFade, true, true, c2, 42);
    const Pt eye = project(58, -5, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.6f * scale, 1.8f, 2.8f), dir, 0x7FBF);
    return;
  }

  if (shapeId == 4) { // Neon Tetra (electric cyan stripe + crimson belly)
    static constexpr Pt kBody[13] = {
      {84,0},{54,-15},{8,-17},{-34,-12},{-62,-6},{-94,-21},{-78,0},{-94,21},{-62,6},{-34,13},{8,17},{54,14},{84,0}
    };
    const Pt dorsal[4] = {{18,-16},{4,-33 + finFlut * 0.45f},{-16,-28 + finFlut * 0.7f},{-18,-14}};
    mapPts(dorsal, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, 0x6FBF, 0.78f * depthFade, false, true, c1, 34);
    mapPts(kBody, 13, tmp, sh); cv.drawSmoothStroke(tmp, 13, c1, 0.96f * depthFade, true, true, 0x11CD, 60, true, true);
    const Pt stripe[4] = {{64,-4},{24,-6},{-18,-4},{-56,-1}};
    const Pt belly[3]  = {{4,6},{-30,7},{-64,2}};
    mapPts(stripe, 4, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 4, 0x2FDF, 0.98f * depthFade, false, false, 0, 0, true, true);
    mapPts(belly, 3, tmp, sh + 0.5f);  cv.drawSmoothStroke(tmp, 3, 0xF9EC, 0.94f * depthFade);
    const Pt eye = project(64, -3.5f, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.4f * scale, 1.6f, 2.5f), dir, 0x5FBF);
    return;
  }

  if (shapeId == 5) { // Goldfish Veil (distinct plump egg-shaped body + double butterfly veil tail!)
    const float wv = reef::fastSin(phase * 0.95f - 1.1f) * 5.2f;
    // Upper & lower butterfly tail lobes
    const Pt tailTop[5] = {{-36,-8},{-72,-44 + wv * 0.6f},{-106,-28 + wv},{-96,-4 + wv * 0.5f},{-42,0}};
    const Pt tailBot[5] = {{-42,0},{-96,4 - wv * 0.5f},{-106,30 - wv},{-72,46 - wv * 0.6f},{-36,10}};
    mapPts(tailTop, 5, tmp, sh); cv.drawSmoothStroke(tmp, 5, c2, 0.86f * depthFade, true, true, ca, 46, true, true);
    mapPts(tailBot, 5, tmp, sh); cv.drawSmoothStroke(tmp, 5, c2, 0.86f * depthFade, true, true, ca, 46, true, true);
    static constexpr float rayY[4] = {-24, -10, 10, 24};
    for (int r = 0; r < 4; ++r) {
      const float rWv = reef::fastSin(phase * 1.1f - r * 0.6f) * 4.0f;
      const Pt ray[3] = {{-40, rayY[r] * 0.25f}, {-72, rayY[r] * 0.8f + rWv * 0.5f}, {-100, rayY[r] + rWv}};
      mapPts(ray, 3, tmp, sh + 0.3f); cv.drawSmoothStroke(tmp, 3, ca, 0.70f * depthFade);
    }
    const Pt dorsal[4] = {{26,-28},{6,-48 + wv * 0.4f},{-22,-42 + wv * 0.6f},{-34,-18}};
    const Pt pelvic[4] = {{14,32},{-2,46 - wv * 0.4f},{-24,38 - wv * 0.5f},{-28,22}};
    mapPts(dorsal, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, c2, 0.82f * depthFade, false, true, c1, 40);
    mapPts(pelvic, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, c2, 0.76f * depthFade, false, true, c1, 36);
    // Plump rounded goldfish torso (much rounder belly than betta!)
    static constexpr Pt kBody[10] = {
      {72,2},{54,-22},{22,-32},{-16,-28},{-42,-11},{-42,11},{-16,32},{24,36},{56,24},{72,2}
    };
    mapPts(kBody, 10, tmp, backWall); cv.drawSmoothStroke(tmp, 10, c1, (turning ? 0.42f : 0.28f) * depthFade, true);
    mapPts(kBody, 10, tmp, sh); cv.drawSmoothStroke(tmp, 10, c1, 0.98f * depthFade, true, true, 0x99A1, 72, true, true);
    const Pt spec[3] = {{46,-17},{16,-24},{-18,-18}};
    mapPts(spec, 3, tmp, sh + 0.5f); cv.drawSmoothStroke(tmp, 3, ca, 0.54f * depthFade);
    const Pt gill[3] = {{44,-14},{38 - gillOpen * 4.2f,2},{42,18}};
    mapPts(gill, 3, tmp, sh + 0.8f); cv.drawSmoothStroke(tmp, 3, ca, 0.72f * depthFade);
    const Pt pec[4] = {{28,10},{14,26 + pecSwing * 0.7f},{4,18 + pecSwing * 0.5f},{20,8}};
    mapPts(pec, 4, tmp, sh + 1.0f); cv.drawSmoothStroke(tmp, 4, c2, 0.78f * depthFade, true, true, ca, 44);
    const Pt eye = project(52, -7, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(5.0f * scale, 1.8f, 3.0f), dir, ca);
    return;
  }

  if (shapeId == 6) { // Lionfish (6 feathered dorsal spines + 4 radiating fan pectoral rays + 4 zebra bars)
    static constexpr Pt kBody[11] = {
      {78,2},{44,-24},{-20,-24},{-58,-10},{-94,-26},{-82,0},{-94,26},{-58,10},{-20,24},{44,24},{78,2}
    };
    for (int i = 0; i < 6; ++i) {
      const float bx = 38.0f - i * 15.0f, tx = bx - 14.0f - i * 2.5f;
      const float ty = -56.0f + std::fabs(i - 2.0f) * 5.0f + finFlut * 0.6f;
      const Pt sp[3] = {{bx, -22}, {(bx + tx) * 0.5f + 3, (ty - 22) * 0.5f}, {tx, ty}};
      mapPts(sp, 3, tmp, sh); cv.drawSmoothStroke(tmp, 3, (i & 1) ? c2 : ca, 0.88f * depthFade);
    }
    mapPts(kBody, 11, tmp, backWall); cv.drawSmoothStroke(tmp, 11, c1, (turning ? 0.38f : 0.24f) * depthFade, true);
    mapPts(kBody, 11, tmp, sh); cv.drawSmoothStroke(tmp, 11, c1, 0.98f * depthFade, true, true, 0x60A2, 66, true, true);
    static constexpr float barX[4] = {32, 8, -16, -38};
    for (int i = 0; i < 4; ++i) {
      const Pt b[3] = {{barX[i], -21}, {barX[i] - 4, 0}, {barX[i], 21}};
      mapPts(b, 3, tmp, sh + 0.5f); cv.drawSmoothStroke(tmp, 3, c2, 0.84f * depthFade);
    }
    // 4 signature radiating fan pectoral rays!
    for (int i = 0; i < 4; ++i) {
      const float fanAng = 0.55f + i * 0.34f;
      const Pt ray[3] = {
        {32, 8},
        {32 - reef::fastCos(fanAng) * 26.0f, 10 + reef::fastSin(fanAng) * 26.0f + pecSwing * 0.5f},
        {32 - reef::fastCos(fanAng) * 48.0f, 12 + reef::fastSin(fanAng) * 48.0f + pecSwing * 0.8f}
      };
      mapPts(ray, 3, tmp, sh + 0.9f); cv.drawSmoothStroke(tmp, 3, (i & 1) ? ca : c2, 0.82f * depthFade);
    }
    const Pt gill[3] = {{48,-12},{42 - gillOpen * 3.8f,0},{46,12}};
    mapPts(gill, 3, tmp, sh + 0.8f); cv.drawSmoothStroke(tmp, 3, c2, 0.66f * depthFade);
    const Pt eye = project(56, -5, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.6f * scale, 1.8f, 2.8f), dir, c2);
    return;
  }

  if (shapeId == 7) { // Pufferfish (plump round 3D body + subtle spines + cute belly arc + big eye)
    Pt body[16];
    for (int i = 0; i < 16; ++i) {
      const float a = (6.2831853f * i) / 16.0f;
      body[i] = {12.0f + reef::fastCos(a) * 56.0f, reef::fastSin(a) * 44.0f};
    }
    const Pt tail[5] = {{-44,-8},{-82,-22},{-74,0},{-82,22},{-44,8}};
    mapPts(body, 16, tmp, backWall); cv.drawSmoothStroke(tmp, 16, c1, (turning ? 0.38f : 0.25f) * depthFade, true);
    mapPts(tail, 5, tmp, sh); cv.drawSmoothStroke(tmp, 5, ca, 0.88f * depthFade, true, true, c1, 46, false, true);
    mapPts(body, 16, tmp, sh); cv.drawSmoothStroke(tmp, 16, c1, 0.98f * depthFade, true, true, 0x7242, 68, true, true);
    // Cute subtle dorsal & ventral puffer spines
    static constexpr float spAng[6] = {-2.2f, -1.6f, -1.0f, 1.0f, 1.6f, 2.2f};
    for (int i = 0; i < 6; ++i) {
      const float ca_ = reef::fastCos(spAng[i]), sa_ = reef::fastSin(spAng[i]);
      const Pt sp[2] = {{12 + ca_ * 55, sa_ * 43}, {12 + ca_ * 64, sa_ * 52}};
      mapPts(sp, 2, tmp, sh); cv.drawSmoothStroke(tmp, 2, c2, 0.72f * depthFade);
    }
    const Pt belly[3] = {{34,20},{10,27},{-18,20}};
    mapPts(belly, 3, tmp, sh + 0.5f); cv.drawSmoothStroke(tmp, 3, c2, 0.78f * depthFade);
    const Pt pec[4] = {{14,8},{0,20 + pecSwing * 0.7f},{-8,10 + pecSwing * 0.4f},{6,4}};
    mapPts(pec, 4, tmp, sh + 1.0f); cv.drawSmoothStroke(tmp, 4, ca, 0.80f * depthFade, true);
    const Pt eye = project(46, -12, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(5.5f * scale, 2.0f, 3.2f), dir, c2);
    return;
  }

  if (shapeId == 8) { // Classic Ray (1:1 port of CLASSIC_RAY_ART 3D volumetric wireframe + elevated spine & 9-seg whip tail!)
    // Local coordinates scaled 1.65x from ReefArt.h [-24..26, -42..42] to match our renderer scale
    auto pRay = [&](float vx, float vy, float vz) -> Pt {
      return project(vx * 1.65f, vy * 1.65f, vz * 2.2f);
    };
    auto drawSide = [&](float s) {
      // Cephalic head lobe -> leading wing edge -> trailing wing edge -> tail root
      const Pt lead[12] = {
        pRay(16, 0, 0.6f), pRay(21, s * 5.1f, 0.6f), pRay(26, s * 5.2f, 0.5f),
        pRay(23.6f, s * 8.9f, 0.4f), pRay(18, s * 12, 0.1f), pRay(18.9f, s * 18, 0),
        pRay(17.6f, s * 24, 0), pRay(14.5f, s * 29.6f, 0), pRay(9.7f, s * 34.7f, 0),
        pRay(3.5f, s * 38.9f, 0), pRay(-4, s * 42, 0), pRay(-9.2f, s * 26, 0)
      };
      const Pt trail[5] = {
        pRay(-4, s * 42, 0), pRay(-9.2f, s * 26, 0), pRay(-14, s * 13.4f, 0),
        pRay(-18, s * 6.5f, 0), pRay(-24, 0, 0)
      };
      cv.drawPolyStroke(lead, 11, c1, 0.98f * depthFade, false, false, 0, 0, true, true);
      cv.drawPolyStroke(trail, 5, c2, 0.88f * depthFade, false, false, 0, 0, false, true);
      // 3D elevated inner dorsal contour ribs (z = +1.5 & +0.7 -> unmistakable 3D domed volume!)
      const Pt rib1[5] = {
        pRay(13, s * 4.5f, 1.5f), pRay(4, s * 9.6f, 1.6f), pRay(-1, s * 9.8f, 1.6f),
        pRay(-9.5f, s * 6.6f, 1.4f), pRay(-14, s * 3.5f, 1.2f)
      };
      const Pt rib2[4] = {
        pRay(8, s * 11.5f, 0.7f), pRay(0, s * 18.2f, 0.7f), pRay(-8, s * 15.6f, 0.6f), pRay(-11, s * 12, 0.5f)
      };
      cv.drawSmoothStroke(rib1, 5, c2, 0.72f * depthFade);
      cv.drawSmoothStroke(rib2, 4, c2, 0.54f * depthFade);
    };

    // Subtle translucent wing silhouette fill + lower belly keel (z = -2.0) for 3D stereopsis
    const Pt wingPoly[10] = {
      pRay(24, -6, 0.3f), pRay(18, -18, 0), pRay(-4, -42, 0), pRay(-14, -14, 0), pRay(-24, 0, 0),
      pRay(-14, 14, 0), pRay(-4, 42, 0), pRay(18, 18, 0), pRay(24, 6, 0.3f), pRay(16, 0, 0.5f)
    };
    cv.fillDorsalGrad(wingPoly, 10, c1, 0x08CE, static_cast<uint32_t>(34.0f * depthFade));
    const Pt keel[4] = {pRay(14, 0, -2.2f), pRay(2, 0, -2.6f), pRay(-10, 0, -2.0f), pRay(-20, 0, -0.8f)};
    cv.drawSmoothStroke(keel, 4, 0x098C, 0.45f * depthFade);

    drawSide(-1.0f);
    drawSide(1.0f);

    // High-domed 3D dorsal spine ridge (z = +2.4)
    const Pt spine[5] = {pRay(14, 0, 2.2f), pRay(4, 0, 2.5f), pRay(-4, 0, 2.3f), pRay(-14, 0, 1.8f), pRay(-22, 0, 1.0f)};
    cv.drawSmoothStroke(spine, 5, ca, 0.82f * depthFade, false, false, 0, 0, true);

    // 9-segment 3D undulating whip tail (rigid Z = 1000 + localZ)
    Pt tail[10];
    tail[0] = pRay(-24, 0, 0);
    for (int i = 1; i <= 9; ++i) {
      const float u = i / 9.0f;
      const float s = reef::fastSin(phase * 1.15f - u * 4.2f);
      tail[i] = project((-24.0f - i * 4.5f) * 1.65f, u * 8.5f * s, 1000.0f + u * 5.0f * s);
    }
    cv.drawPolyStroke(tail, 10, c2, 0.86f * depthFade);

    // Glowing twin eyes
    const Pt eL = pRay(19, -8.5f, 1.3f), eR = pRay(19, 8.5f, 1.3f);
    cv.drawGlowDot(int(eL.x), int(eL.y), ca);
    cv.drawGlowDot(int(eR.x), int(eR.y), ca);
    return;
  }

  if (shapeId == 9) { // Manta Ray (1:1 bio-anatomy-catalog.js: twin curled cephalic horns + crescent wings + 3D dome + 10-node whip tail!)
    // Underside belly rim (z = -5.5) for thick 3D body depth
    const Pt belly[7] = {
      project(32, 0, -5.0f), project(14, -22, -4.5f), project(-18, -14, -3.5f),
      project(-38, 0, -2.5f), project(-18, 14, -3.5f), project(14, 22, -4.5f), project(32, 0, -5.0f)
    };
    cv.drawSmoothStroke(belly, 7, 0x114E, 0.48f * depthFade, true);

    // Full crescent manta silhouette with iconic twin forward cephalic horns!
    static constexpr Pt kWing[19] = {
      {44, -9}, {60, -14}, {64, -7}, {50, -3},
      {42, 0},
      {50, 3}, {64, 7}, {60, 14}, {44, 9},
      {24, 26}, {-4, 70}, {-28, 42}, {-44, 15},
      {-54, 0},
      {-44, -15}, {-28, -42}, {-4, -70}, {24, -26}, {44, -9}
    };
    mapPts(kWing, 19, tmp, 0.0f);
    cv.drawSmoothStroke(tmp, 19, c1, 0.98f * depthFade, true, true, 0x10EC, 58, true, true);

    // Twin curled cephalic horn accents (bright rim)
    const Pt hornL[3] = {project(44,-9,1.2f), project(60,-14,1.6f), project(64,-7,1.4f)};
    const Pt hornR[3] = {project(44, 9,1.2f), project(60, 14,1.6f), project(64, 7,1.4f)};
    cv.drawSmoothStroke(hornL, 3, ca, 0.92f * depthFade, false, false, 0, 0, true);
    cv.drawSmoothStroke(hornR, 3, ca, 0.92f * depthFade, false, false, 0, 0, true);

    // 2 pairs of elevated curved 3D wing ribs
    const Pt ribL1[3] = {project(34,-10,2.8f), project(2,-48,1.5f), project(-24,-24,1.2f)};
    const Pt ribR1[3] = {project(34, 10,2.8f), project(2, 48,1.5f), project(-24, 24,1.2f)};
    const Pt ribL2[3] = {project(20,-8,3.6f),  project(-4,-30,2.2f), project(-30,-12,1.6f)};
    const Pt ribR2[3] = {project(20, 8,3.6f),  project(-4, 30,2.2f), project(-30, 12,1.6f)};
    cv.drawSmoothStroke(ribL1, 3, c2, 0.80f * depthFade);
    cv.drawSmoothStroke(ribR1, 3, c2, 0.80f * depthFade);
    cv.drawSmoothStroke(ribL2, 3, ca, 0.56f * depthFade);
    cv.drawSmoothStroke(ribR2, 3, ca, 0.56f * depthFade);

    // Raised 3D dorsal spine ridge
    const Pt spine[4] = {project(38,0,4.5f), project(10,0,6.2f), project(-18,0,4.8f), project(-50,0,1.2f)};
    cv.drawSmoothStroke(spine, 4, ca, 0.86f * depthFade, false, false, 0, 0, true);

    // 10-node undulating 3D whip tail
    Pt tail[10];
    tail[0] = project(-52, 0, 0.5f);
    for (int i = 1; i <= 9; ++i) {
      const float u = i / 9.0f;
      const float s = reef::fastSin(phase * 1.1f - u * 4.4f);
      tail[i] = project(-52.0f - i * 6.5f, u * 11.0f * s, 1000.0f + u * 6.0f * s);
    }
    cv.drawPolyStroke(tail, 10, c2, 0.88f * depthFade);

    // Twin anatomical eyes on outer cephalic base
    const Pt eL = project(44, -13, 2.2f), eR = project(44, 13, 2.2f);
    cv.drawAnatomicalEye(eL.x, eL.y, clampf(3.0f * scale, 1.4f, 2.0f), dir, ca);
    cv.drawAnatomicalEye(eR.x, eR.y, clampf(3.0f * scale, 1.4f, 2.0f), dir, ca);
    return;
  }

  if (shapeId == 10) { // Whale Shark (1:1 bio-anatomy-catalog.js: broad blunt flat snout + 10 pulsing star spots + wide pecs + 3 gill slits!)
    static constexpr Pt kBody[14] = {
      {96,0},{86,-20},{42,-30},{-8,-48},{-24,-25},{-68,-12},{-104,-34},{-88,0},
      {-102,26},{-68,12},{-14,26},{46,26},{86,16},{96,0}
    };
    const float pecSway = reef::fastSin(pecPhase * 0.55f) * 4.5f;
    mapPts(kBody, 14, tmp, backWall); cv.drawSmoothStroke(tmp, 14, c1, (turning ? 0.38f : 0.24f) * depthFade, true);
    const Pt farPec[3] = {{34,16},{10,44 - pecSway * 0.5f},{-12,20}};
    mapPts(farPec, 3, tmp, backWall * 1.1f); cv.drawSmoothStroke(tmp, 3, 0x1377, 0.45f * depthFade, true);
    mapPts(kBody, 14, tmp, sh); cv.drawSmoothStroke(tmp, 14, c1, 0.98f * depthFade, true, true, 0x098C, 66, true, true);
    // 10 iconic pulsing bioluminescent dorsal star-spots!
    static constexpr Pt kSpots[10] = {
      {58,-12},{40,-16},{22,-14},{4,-16},{-16,-12},{-36,-8},{46,-2},{26,0},{6,-2},{-14,0}
    };
    for (int i = 0; i < 10; ++i) {
      const Pt sp = project(kSpots[i].x, kSpots[i].y, sh + 0.7f);
      const float pulse = 0.65f + 0.35f * reef::fastSin(phase * 0.8f + i * 0.9f);
      cv.drawGlowDot(int(sp.x), int(sp.y), scale565(ca, static_cast<uint32_t>(pulse * 255.0f)));
    }
    // 3 breathing gill slits
    for (int i = 0; i < 3; ++i) {
      const float gx = 54.0f - i * 6.5f;
      const Pt slit[3] = {{gx,-6},{gx - 1.5f - gillOpen * 2.0f,2},{gx - 1.5f,10}};
      mapPts(slit, 3, tmp, sh + 0.8f); cv.drawSmoothStroke(tmp, 3, c2, (0.62f + gillOpen * 0.25f) * depthFade);
    }
    // Broad foreground pectoral wing
    const Pt nearPec[4] = {{36,16},{8,52 + pecSway},{-14,22 + pecSway * 0.4f},{-4,16}};
    mapPts(nearPec, 4, tmp, sh + 1.0f); cv.drawSmoothStroke(tmp, 4, c2, 0.88f * depthFade, true, true, c1, 46, false, true);
    const Pt eye = project(78, -5.5f, sh + 0.9f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.0f * scale, 1.8f, 2.8f), dir, ca);
    return;
  }

  if (shapeId == 11) { // Arowana (1:1 bio-anatomy-catalog.js: flat dorsal + upturned jaw + twin dragon barbels + rear silk curtains + sickle pec!)
    const float wv = reef::fastSin(phase * 1.0f - 1.0f) * 3.8f;
    // Flowing posterior dorsal & anal silk curtains
    const Pt dorsal[4] = {{-10,-19},{-54,-36 + wv * 0.6f},{-94,-26 + wv},{-84,-12}};
    const Pt anal[4]   = {{-2,22},{-52,38 - wv * 0.6f},{-94,26 - wv},{-84,12}};
    mapPts(dorsal, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, c2, 0.86f * depthFade, false, true, ca, 42);
    mapPts(anal, 4, tmp, sh);   cv.drawSmoothStroke(tmp, 4, c2, 0.86f * depthFade, false, true, ca, 42);
    // Majestic elongated dragon body (flat dorsal, upturned mouth)
    static constexpr Pt kBody[11] = {
      {96,-5},{68,-18},{14,-20},{-54,-16},{-98,-20},{-90,0},{-98,20},{-54,18},{14,24},{68,18},{96,-5}
    };
    mapPts(kBody, 11, tmp, backWall); cv.drawSmoothStroke(tmp, 11, c1, (turning ? 0.38f : 0.25f) * depthFade, true);
    mapPts(kBody, 11, tmp, sh); cv.drawSmoothStroke(tmp, 11, c1, 0.98f * depthFade, true, true, 0x9982, 70, true, true);
    // Twin curved forward dragon barbels!
    const float bWag = reef::fastSin(phase * 1.4f) * 2.5f;
    const Pt barb1[3] = {{94,-6},{108,-16 + bWag},{116,-10 + bWag}};
    const Pt barb2[3] = {{93,-1},{107, 10 - bWag},{114, 6 - bWag}};
    mapPts(barb1, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, ca, 0.92f * depthFade, false, false, 0, 0, true);
    mapPts(barb2, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, ca, 0.84f * depthFade);
    // Golden scale shimmer lateral line + breathing gill + long sickle pectoral fin
    const Pt sheen[4] = {{64,-3},{20,-4},{-26,-2},{-64,0}};
    mapPts(sheen, 4, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 4, ca, 0.72f * depthFade);
    const Pt gill[3] = {{58,-12},{52 - gillOpen * 4.0f,2},{56,14}};
    mapPts(gill, 3, tmp, sh + 0.8f); cv.drawSmoothStroke(tmp, 3, ca, 0.68f * depthFade);
    const Pt pec[4] = {{42,14},{16,42 + pecSwing * 0.7f},{4,32 + pecSwing * 0.5f},{28,16}};
    mapPts(pec, 4, tmp, sh + 1.0f); cv.drawSmoothStroke(tmp, 4, c2, 0.86f * depthFade, true, true, ca, 44);
    const Pt eye = project(74, -6, sh + 1.0f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.2f * scale, 1.8f, 2.8f), dir, ca);
    return;
  }

  if (shapeId == 12) { // Sea Turtle (1:1 port of renderNeonTurtle: 3D plastron + high-domed carapace + 3 hex scutes + dome ribs + figure-8 3D flippers!)
    constexpr float kS = 2.05f; // maps renderNeonTurtle's [-29..34] cleanly into renderer space
    auto domeZ = [](float x, float y) -> float {
      const float nx = (x - 1.0f) / 21.0f, ny = y / 16.0f;
      const float r2 = nx * nx + ny * ny;
      return r2 >= 1.0f ? 0.0f : std::sqrt(1.0f - r2) * 11.5f;
    };
    auto pT = [&](float vx, float vy, float vz) -> Pt {
      return project(vx * kS, vy * kS, 1000.0f + vz * kS);
    };

    // 1. Lower plastron belly ring (z = -3.6) for undeniable 3D shell thickness!
    Pt belly[14];
    for (int i = 0; i < 14; ++i) {
      const float a = (6.2831853f * i) / 14.0f;
      const float ca_ = reef::fastCos(a), sa_ = reef::fastSin(a);
      belly[i] = pT(ca_ * 14.5f + 1.0f, sa_ * 10.5f * (1.0f - 0.14f * std::max(0.0f, -ca_)), -3.6f);
    }
    cv.drawPolyStroke(belly, 14, 0x0B88, 0.48f * depthFade, true);

    // 2. Figure-8 3D stroking front flippers + trailing rear rudder flippers
    const float strokeDown = reef::fastSin(phase * 0.78f);
    const float strokeSweep = reef::fastCos(phase * 0.78f);
    for (int si = 0; si < 2; ++si) {
      const float side = (si == 0) ? -1.0f : 1.0f;
      const float flapZ = -strokeDown * 11.5f;
      const float sweepX = strokeSweep * 6.5f;
      const float tipY = side * (34.0f - std::fabs(strokeDown) * 3.5f);
      const Pt fin[5] = {
        pT(14, side * 13, 0.2f),
        pT(17 + sweepX * 0.5f, side * 23, flapZ * 0.45f + 1.5f),
        pT(11 + sweepX, tipY, flapZ),
        pT(3 + sweepX * 0.7f, side * 26, flapZ * 0.75f - 1.0f),
        pT(5, side * 15, -0.5f)
      };
      cv.drawPolyStroke(fin, 5, c2, 0.92f * depthFade, true, true, c1, 42, false, true);
      cv.drawPolyStroke(fin, 3, ca, 0.68f * depthFade); // leading-edge bone highlight

      const float rearSwing = reef::fastSin(phase * 0.78f - 1.4f) * 2.5f;
      const Pt rear[4] = {
        pT(-17, side * 8, -0.4f), pT(-25, side * 13.5f, rearSwing - 1.2f),
        pT(-29, side * 9.5f, rearSwing - 1.8f), pT(-21, side * 4.5f, -0.6f)
      };
      cv.drawPolyStroke(rear, 4, c2, 0.78f * depthFade, true, true, c1, 34);
    }

    // 3. Sculpted teardrop carapace outer rim (bold outer silhouette)
    Pt rim[20];
    for (int i = 0; i < 20; ++i) {
      const float a = (6.2831853f * i) / 20.0f;
      const float ca_ = reef::fastCos(a), sa_ = reef::fastSin(a);
      const float rx = ca_ > 0 ? 20.5f : 22.0f;
      const float ry = 16.5f * (1.0f + 0.14f * std::max(0.0f, ca_) - 0.34f * std::max(0.0f, -ca_));
      rim[i] = pT(ca_ * rx + 1.0f, sa_ * ry, 0.4f);
    }
    cv.drawPolyStroke(rim, 20, c1, 0.98f * depthFade, true, true, 0x0A67, 56, true, true);

    // 4. 3 Raised 3D Hexagonal Central Scutes on the high carapace dome!
    static constexpr float kScute[3][4] = {{10.0f, 0, 5.2f, 4.4f}, {0.5f, 0, 5.8f, 5.2f}, {-9.5f, 0, 5.0f, 4.0f}};
    for (int s = 0; s < 3; ++s) {
      Pt hex[6];
      for (int i = 0; i < 6; ++i) {
        const float a = (6.2831853f * i) / 6.0f;
        const float px = kScute[s][0] + reef::fastCos(a) * kScute[s][2];
        const float py = kScute[s][1] + reef::fastSin(a) * kScute[s][3];
        hex[i] = pT(px, py, domeZ(px, py) + 0.8f);
      }
      cv.drawPolyStroke(hex, 6, ca, 0.84f * depthFade, true);
    }
    // Descending lateral curved dome ribs
    for (int si = 0; si < 2; ++si) {
      const float side = (si == 0) ? -1.0f : 1.0f;
      const float rPts[3][3][2] = {
        {{10.0f, side * 4.4f}, {12.5f, side * 10.5f}, {13.5f, side * 15.2f}},
        {{0.5f,  side * 5.2f}, {1.0f,  side * 11.2f}, {1.0f,  side * 16.3f}},
        {{-9.5f, side * 4.0f}, {-10.5f, side * 9.5f}, {-12.0f, side * 12.6f}}
      };
      for (int r = 0; r < 3; ++r) {
        const Pt rib[3] = {
          pT(rPts[r][0][0], rPts[r][0][1], domeZ(rPts[r][0][0], rPts[r][0][1]) + 0.3f),
          pT(rPts[r][1][0], rPts[r][1][1], domeZ(rPts[r][1][0], rPts[r][1][1]) + 0.3f),
          pT(rPts[r][2][0], rPts[r][2][1], domeZ(rPts[r][2][0], rPts[r][2][1]) + 0.3f)
        };
        cv.drawSmoothStroke(rib, 3, c2, 0.62f * depthFade);
      }
    }

    // 5. Lifted 3D sculpted head + twin eyes + short tail
    const float headBob = reef::fastSin(phase * 0.4f) * 1.1f;
    const Pt head[7] = {
      pT(19,-4.2f,0.5f), pT(26,-5.0f,2.2f + headBob), pT(32,-2.6f,2.4f + headBob),
      pT(33.5f,0,1.8f + headBob), pT(32,2.6f,2.4f + headBob), pT(26,5.0f,2.2f + headBob), pT(19,4.2f,0.5f)
    };
    cv.drawPolyStroke(head, 7, c1, 0.94f * depthFade, true, true, c2, 48, false, true);
    const Pt tailTip[2] = {pT(-21, 0, -0.4f), pT(-26, 0, -1.2f)};
    cv.drawPolyStroke(tailTip, 2, c2, 0.72f * depthFade);
    const Pt eL = pT(29, -3.8f, 3.0f + headBob), eR = pT(29, 3.8f, 3.0f + headBob);
    cv.drawGlowDot(int(eL.x), int(eL.y), 0xFFBA);
    cv.drawGlowDot(int(eR.x), int(eR.y), 0xFFBA);
    return;
  }

  if (shapeId == 13) { // Neon Shark (1:1 bio-anatomy.js shark: tall dorsal + far/near pecs + 3 breathing gill slits + crescent tail)
    static constexpr Pt kBody[16] = {
      {96,3},{68,-16},{24,-24},{-2,-56},{-16,-22},{-46,-15},{-54,-23},{-64,-10},
      {-102,-36},{-85,-2},{-98,26},{-64,9},{-12,20},{34,19},{68,13},{96,3}
    };
    const float pecSway = reef::fastSin(pecPhase * 0.65f) * 4.0f;
    mapPts(kBody, 16, tmp, backWall); cv.drawSmoothStroke(tmp, 16, c1, (turning ? 0.38f : 0.26f) * depthFade, true);
    const Pt farPec[3] = {{26,12},{6,40 - pecSway * 0.6f},{-12,16}};
    mapPts(farPec, 3, tmp, backWall * 1.15f); cv.drawSmoothStroke(tmp, 3, 0x2397, 0.48f * depthFade, true);
    mapPts(kBody, 16, tmp, sh); cv.drawSmoothStroke(tmp, 16, c1, 0.98f * depthFade, true, true, 0x118A, 68, true, true);
    const Pt lat[4] = {{66,-3},{20,-6},{-24,-4},{-62,-1}};
    mapPts(lat, 4, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 4, c2, 0.78f * depthFade);
    for (int i = 0; i < 3; ++i) {
      const float gx = 46.0f - i * 6.5f;
      const Pt slit[3] = {{gx,-5},{gx - 1.5f - gillOpen * 2.2f,1.5f},{gx - 1.8f,8}};
      mapPts(slit, 3, tmp, sh + 0.7f); cv.drawSmoothStroke(tmp, 3, ca, (0.68f + gillOpen * 0.3f) * depthFade);
    }
    const Pt nearPec[4] = {{28,12},{4,47 + pecSway},{-16,20 + pecSway * 0.4f},{-6,14}};
    mapPts(nearPec, 4, tmp, sh + 0.9f); cv.drawSmoothStroke(tmp, 4, c2, 0.90f * depthFade, true, true, c1, 46, false, true);
    const Pt eye = project(72, -4.5f, sh + 0.8f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.0f * scale, 1.8f, 3.0f), dir, ca);
    return;
  }

  if (shapeId == 14) { // Barracuda (1:1 bio-anatomy-catalog.js: razor torpedo + twin separated dorsal fins + rear anal + scissor tail + 3 chevron stripes!)
    static constexpr Pt kBody[11] = {
      {104,0},{68,-12},{0,-14},{-64,-8},{-104,-25},{-84,0},{-104,25},{-64,8},{0,14},{68,12},{104,0}
    };
    const Pt d1[3] = {{14,-13},{0,-28 + finFlut * 0.4f},{-12,-12}};
    const Pt d2[3] = {{-34,-11},{-48,-24 + finFlut * 0.5f},{-58,-9}};
    const Pt an[3] = {{-32,11},{-48,24 - finFlut * 0.5f},{-58,9}};
    mapPts(kBody, 11, tmp, backWall); cv.drawSmoothStroke(tmp, 11, c2, (turning ? 0.36f : 0.24f) * depthFade, true);
    mapPts(d1, 3, tmp, sh); cv.drawSmoothStroke(tmp, 3, c2, 0.86f * depthFade, false, true, c1, 38);
    mapPts(d2, 3, tmp, sh); cv.drawSmoothStroke(tmp, 3, c2, 0.86f * depthFade, false, true, c1, 38);
    mapPts(an, 3, tmp, sh); cv.drawSmoothStroke(tmp, 3, c2, 0.82f * depthFade, false, true, c1, 36);
    mapPts(kBody, 11, tmp, sh); cv.drawSmoothStroke(tmp, 11, c1, 0.98f * depthFade, true, true, 0x1A6F, 64, true, true);
    // 3 swept predator chevron bars + silver lateral flash
    static constexpr float chevX[3] = {38, 12, -14};
    for (int i = 0; i < 3; ++i) {
      const Pt ch[3] = {{chevX[i], -12}, {chevX[i] - 5, -1}, {chevX[i] - 1, 8}};
      mapPts(ch, 3, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 3, ca, 0.86f * depthFade);
    }
    const Pt lat[3] = {{72,0},{10,0},{-64,0}};
    mapPts(lat, 3, tmp, sh + 0.5f); cv.drawSmoothStroke(tmp, 3, c2, 0.62f * depthFade);
    const Pt eye = project(80, -3.5f, sh + 0.9f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(3.8f * scale, 1.7f, 2.6f), dir, ca);
    return;
  }

  if (shapeId == 15) { // Moray Eel (1:1 bio-anatomy-catalog.js: sinuous ribbon body + continuous undulating dorsal fin crest + yellow predator eye!)
    const float w1 = reef::fastSin(phase * 1.1f) * 5.0f;
    const float w2 = reef::fastSin(phase * 1.1f - 1.6f) * 7.5f;
    const float w3 = reef::fastSin(phase * 1.1f - 3.2f) * 9.0f;
    const Pt crest[6] = {
      {72,-14},{34,-24 + w1 * 0.6f},{-6,-26 + w2 * 0.7f},{-48,-22 + w3 * 0.7f},{-88,-12 + w3},{-104,w3}
    };
    mapPts(crest, 6, tmp, sh); cv.drawSmoothStroke(tmp, 6, c2, 0.88f * depthFade, false, true, c1, 40, false, true);
    const Pt body[11] = {
      {92,-4},{60,-15},{18,-12 + w1 * 0.5f},{-24,-14 + w2 * 0.6f},{-68,-10 + w3 * 0.7f},{-106,w3},
      {-68,10 + w3 * 0.7f},{-24,8 + w2 * 0.6f},{18,12 + w1 * 0.5f},{60,11},{92,6}
    };
    mapPts(body, 11, tmp, sh); cv.drawSmoothStroke(tmp, 11, c1, 0.98f * depthFade, true, true, 0x20CD, 68, true, true);
    // Open predator jaw accent + gill pore
    const Pt jaw[2] = {{92, 2}, {74, 4}};
    mapPts(jaw, 2, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 2, ca, 0.76f * depthFade);
    const Pt gp = project(56, 0, sh + 0.7f);
    cv.drawGlowDot(int(gp.x), int(gp.y), c2);
    const Pt eye = project(78, -5.5f, sh + 0.9f);
    cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.0f * scale, 1.8f, 2.8f), dir, 0xFF4C);
    return;
  }

  // Seahorse (16): plump segmented belly polygon + rapid fluttering translucent dorsal fin + 4 bony armor rings + curled tail!
  const Pt flutter[4] = {{-6,-18},{-26,-22 + finFlut * 1.1f},{-26,-2 - finFlut * 0.9f},{-6,2}};
  mapPts(flutter, 4, tmp, sh); cv.drawSmoothStroke(tmp, 4, c2, 0.86f * depthFade, true, true, ca, 44);
  static constexpr Pt kBelly[10] = {
    {16,-50},{26,-40},{20,-18},{28,4},{14,26},{-6,42},{-12,26},{-4,4},{-8,-26},{6,-46}
  };
  mapPts(kBelly, 10, tmp, backWall); cv.drawSmoothStroke(tmp, 10, c1, 0.30f * depthFade, true);
  mapPts(kBelly, 10, tmp, sh); cv.drawSmoothStroke(tmp, 10, c1, 0.98f * depthFade, true, true, 0x91A2, 68, true, true);
  // Tubular snout + curled prehensile tail
  const Pt snout[2] = {{20,-42},{42,-40}};
  mapPts(snout, 2, tmp, sh); cv.drawSmoothStroke(tmp, 2, c2, 0.92f * depthFade, false, false, 0, 0, false, true);
  static constexpr Pt kTail[5] = {{-6,42},{-10,54},{4,58},{14,48},{6,40}};
  mapPts(kTail, 5, tmp, sh); cv.drawSmoothStroke(tmp, 5, c1, 0.96f * depthFade, false, false, 0, 0, true, true);
  // 4 horizontal bony armor rings across plump belly
  static constexpr float ringY[4] = {-12, -2, 8, 18};
  for (int i = 0; i < 4; ++i) {
    const Pt rg[2] = {{-4, ringY[i]}, {22 - i * 2.0f, ringY[i] + 2}};
    mapPts(rg, 2, tmp, sh + 0.6f); cv.drawSmoothStroke(tmp, 2, ca, 0.74f * depthFade);
  }
  const Pt eye = project(16, -41, sh + 0.9f);
  cv.drawAnatomicalEye(eye.x, eye.y, clampf(4.2f * scale, 1.7f, 2.6f), dir, c2);
}

// Anatomical Jellyfish (bold outer pulsing bell + scalloped rim + 4 radial ribs + glowing gonad crown + 6 tentacles + 2 oral arms)
inline void drawAnatomicalJelly(BioCanvas &cv, float cx, float cy, float s, float phase, float worldCx,
                                uint16_t c1, uint16_t c2, uint16_t ca, float depthFade) {
  const float a = phase * 1.5707963f;
  const float wP = 1.0f + 0.14f * reef::fastCos(a - 0.35f);
  const float sinA = reef::fastSin(a);
  const float bob = 2.4f * reef::fastSin(a - 0.5f);
  const float sc = s / 10.0f;

  // 1. 6 primary waving tentacles + 2 glowing oral arms
  for (int i = 0; i < 6; ++i) {
    const float bx = cx + (-10.0f + i * 4.0f) * wP * sc;
    Pt tPts[6];
    tPts[0] = {bx, cy + (2.0f + bob) * sc};
    for (int k = 1; k <= 5; ++k) {
      const float u = k * 0.2f;
      tPts[k] = {
        bx + reef::fastSin(phase * 2.1f - u * 4.8f + i * 1.05f) * (2.0f + u * 6.5f) * sc + worldCx * u * 8.0f,
        cy + (2.0f + bob + u * 26.0f) * sc
      };
    }
    cv.drawSmoothStroke(tPts, 6, c2, 0.78f * depthFade);
  }
  for (int i = 0; i < 2; ++i) {
    const float bx = cx + (i ? 3.0f : -3.0f) * sc;
    Pt oPts[5];
    oPts[0] = {bx, cy + (1.5f + bob) * sc};
    for (int k = 1; k <= 4; ++k) {
      const float u = k * 0.25f;
      oPts[k] = {
        bx + reef::fastSin(phase * 1.8f - u * 4.0f + i * 2.2f) * (2.5f + u * 4.0f) * sc,
        cy + (1.5f + bob + u * 20.0f) * sc
      };
    }
    cv.drawSmoothStroke(oPts, 5, ca, 0.68f * depthFade);
  }

  // 2. Outer translucent bell dome + scalloped rim (bold outer contour)
  Pt bell[20];
  for (int i = 0; i <= 12; ++i) {
    const float th = 3.14159265f + (3.14159265f * i) / 12.0f;
    bell[i] = {cx + reef::fastCos(th) * 14.5f * wP * sc, cy + (reef::fastSin(th) * 10.8f * (1.0f + 0.17f * sinA) + 2.0f + bob) * sc};
  }
  for (int i = 0; i < 7; ++i) {
    const float u = 1.0f - i / 6.0f;
    bell[13 + i] = {cx + (-14.5f + 29.0f * u) * wP * sc, cy + (2.0f + bob + reef::fastSin(u * 15.7f + a) * 1.4f) * sc};
  }
  cv.drawSmoothStroke(bell, 20, c1, 0.98f * depthFade, true, true, c2, 60, true, true);

  // 3. 4 radial umbrella ribs
  static constexpr float rFrac[4] = {-0.55f, -0.18f, 0.18f, 0.55f};
  for (int i = 0; i < 4; ++i) {
    const float f = rFrac[i];
    const Pt rib[3] = {
      {cx + f * 3.0f * wP * sc, cy + (-7.2f * (1.0f + 0.15f * sinA) + 2.0f + bob) * sc},
      {cx + f * 9.5f * wP * sc, cy + (-3.4f * (1.0f + 0.15f * sinA) + 2.0f + bob) * sc},
      {cx + f * 13.0f * wP * sc, cy + (1.8f + bob) * sc}
    };
    cv.drawSmoothStroke(rib, 3, c2, 0.52f * depthFade);
  }

  // 4. Pulsing glowing inner gonad crown
  Pt crown[7];
  for (int i = 0; i <= 6; ++i) {
    const float th = 3.61f + (2.20f * i) / 6.0f;
    crown[i] = {cx + reef::fastCos(th) * 7.8f * wP * sc, cy + (reef::fastSin(th) * 5.8f * (1.0f + 0.14f * sinA) + 1.2f + bob) * sc};
  }
  cv.drawSmoothStroke(crown, 7, ca, (0.68f + 0.28f * std::max(0.0f, sinA)) * depthFade, false, false, 0, 0, true);
}

// Anatomical Benthic Shrimp (Sakura=18, Crystal=19) / Fiddler Crab (20) / Hermit Crab (21)
inline void drawAnatomicalBenthic(BioCanvas &cv, int shapeId, float cx, float cy, float s,
                                  float dir, float phase, uint16_t c1, uint16_t c2, uint16_t ca) {
  const float sc = (s / 8.5f) * 1.25f;
  const float wag = reef::fastSin(phase);
  auto p = [&](float lx, float ly) -> Pt { return {cx + dir * lx * sc, cy + ly * sc}; };

  if (shapeId == 18 || shapeId == 19) { // Sakura Shrimp (18) / Crystal Red-White Banded Shrimp (19)
    const Pt body[9] = {p(9,-2),p(4,-6),p(-3,-6),p(-9,-2),p(-13,1),p(-9,3),p(-2,2),p(5,2),p(9,-2)};
    const Pt tail[4] = {p(-11,0),p(-17,-3 + wag),p(-17,4 + wag),p(-11,2)};
    const Pt ant1[3] = {p(8,-3),p(15,-7 + wag * 1.5f),p(22,-5 + wag * 2.2f)};
    const Pt ant2[3] = {p(9,-1),p(16,-3 - wag),p(21,-1 - wag * 1.5f)};
    cv.drawSmoothStroke(tail, 4, c2, 0.88f, true, true, c1, 46);
    cv.drawSmoothStroke(body, 9, c1, 0.98f, true, true, c2, 62, true, true);
    if (shapeId == 19) {
      // Iconic alternating crimson-red bands across white crystal shrimp shell!
      static constexpr float bx[3] = {3.5f, -2.5f, -8.0f};
      for (int i = 0; i < 3; ++i) {
        const Pt band[2] = {p(bx[i], -5.2f), p(bx[i] - 0.8f, 2.0f)};
        cv.drawSmoothStroke(band, 2, c2, 0.96f, false, false, 0, 0, false, true);
      }
    }
    cv.drawSmoothStroke(ant1, 3, c2, 0.74f);
    cv.drawSmoothStroke(ant2, 3, ca, 0.60f);
    for (int l = 0; l < 4; ++l) {
      const float lx = 5.0f - l * 3.2f;
      const Pt leg[2] = {p(lx, 2), p(lx - 1.5f + wag * (l & 1 ? 1.2f : -1.2f), 6.5f)};
      cv.drawSmoothStroke(leg, 2, c2, 0.74f);
    }
    const Pt eye = p(6.5f, -3.5f);
    cv.drawAnatomicalEye(eye.x, eye.y, 1.8f * sc, dir, ca);
    return;
  }

  // Fiddler Crab (20) / Hermit Crab (21)
  const Pt shell[8] = {p(-9,1),p(-7,-5),p(-2,-7),p(4,-7),p(8,-4),p(9,1),p(5,4),p(-5,4)};
  cv.drawSmoothStroke(shell, 8, c1, 0.98f, true, true, c2, 64, true, true);
  if (shapeId == 21) { // Spiral neon conch crown on hermit crab
    const Pt sp[5] = {p(-8,-1),p(-5,-6),p(1,-5),p(-2,-1),p(-6,1)};
    cv.drawSmoothStroke(sp, 5, ca, 0.86f);
  }
  const float lift = std::fabs(wag) * 4.0f;
  const Pt claw[5] = {p(7,0),p(13,-3 - lift),p(16,-7 - lift),p(12,-8 - lift),p(9,-3 - lift * 0.5f)};
  cv.drawSmoothStroke(claw, 5, c2, 0.96f, true, true, c1, 58, true, true);
  for (int l = -1; l <= 1; ++l) {
    const Pt leg[3] = {p(l * 4.0f, 3), p(l * 5.5f, 6), p(l * 6.5f + wag * 1.8f, 9)};
    cv.drawSmoothStroke(leg, 3, c1, 0.80f);
  }
  const Pt e1 = p(-3, -8.5f), e2 = p(3, -8.5f);
  cv.drawAnatomicalEye(e1.x, e1.y, 1.7f * sc, dir, ca);
  cv.drawAnatomicalEye(e2.x, e2.y, 1.7f * sc, dir, ca);
}

} // namespace ecoBio
