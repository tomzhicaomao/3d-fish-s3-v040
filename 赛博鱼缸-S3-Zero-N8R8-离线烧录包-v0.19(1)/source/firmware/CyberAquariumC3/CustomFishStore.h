#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <vector>

/**
 * Persists user hand-drawn 32x32 RGB565 sprites in the existing "spiffs" Flash partition via LittleFS.
 * Pixel value 0x0000 is treated as transparent.
 */
class CustomFishStore {
 public:
  static constexpr int kSpriteSize = 32;
  static constexpr int kPixelCount = kSpriteSize * kSpriteSize;
  static constexpr int kMaxSaved = 24;

  struct Meta {
    String id;
    String name;
    uint8_t layer;  // 0=mid fish, 1=top jellyfish, 2=bottom crab/shrimp
  };

  struct LoadedSprite {
    String id;
    uint16_t pixels[kPixelCount];
    uint8_t layer = 0;
  };

  bool ready = false;

  bool begin() {
    if (ready) return true;
    ready = LittleFS.begin(true, "/littlefs", 10, "spiffs");
    if (ready && !LittleFS.exists("/fish")) {
      LittleFS.mkdir("/fish");
    }
    return ready;
  }

  std::vector<Meta> list() {
    std::vector<Meta> out;
    if (!begin()) return out;
    File dir = LittleFS.open("/fish");
    if (!dir || !dir.isDirectory()) return out;
    File f = dir.openNextFile();
    while (f) {
      String fname = f.name();
      const int slash = fname.lastIndexOf('/');
      if (slash >= 0) fname = fname.substring(slash + 1);
      if (fname.endsWith(".cfish")) {
        Meta m;
        m.id = fname.substring(0, fname.length() - 6);
        uint8_t hdr[20]{};
        if (f.read(hdr, sizeof(hdr)) == sizeof(hdr)) {
          m.layer = hdr[0] <= 2 ? hdr[0] : 0;
          char nbuf[19]{};
          memcpy(nbuf, hdr + 1, 18);
          m.name = String(nbuf);
          if (m.name.isEmpty()) m.name = m.id;
          out.push_back(m);
        }
      }
      f.close();
      f = dir.openNextFile();
    }
    dir.close();
    return out;
  }

  bool save(const String &id, const String &name, uint8_t layer, const uint16_t *pixels) {
    if (!begin() || id.isEmpty() || !pixels) return false;
    auto existing = list();
    bool exists = false;
    for (const auto &m : existing) {
      if (m.id == id) { exists = true; break; }
    }
    if (!exists && static_cast<int>(existing.size()) >= kMaxSaved) return false;

    String path = "/fish/" + id + ".cfish";
    File f = LittleFS.open(path, "w");
    if (!f) return false;
    uint8_t hdr[20]{};
    hdr[0] = layer <= 2 ? layer : 0;
    const size_t nlen = std::min<size_t>(name.length(), 18);
    memcpy(hdr + 1, name.c_str(), nlen);
    const size_t w1 = f.write(hdr, sizeof(hdr));
    const size_t w2 = f.write(reinterpret_cast<const uint8_t *>(pixels), kPixelCount * sizeof(uint16_t));
    f.close();
    return w1 == sizeof(hdr) && w2 == kPixelCount * sizeof(uint16_t);
  }

  bool load(const String &id, LoadedSprite &out) {
    if (!begin() || id.isEmpty()) return false;
    String path = "/fish/" + id + ".cfish";
    File f = LittleFS.open(path, "r");
    if (!f) return false;
    uint8_t hdr[20]{};
    const size_t r1 = f.read(hdr, sizeof(hdr));
    const size_t r2 = f.read(reinterpret_cast<uint8_t *>(out.pixels), kPixelCount * sizeof(uint16_t));
    f.close();
    if (r1 != sizeof(hdr) || r2 != kPixelCount * sizeof(uint16_t)) return false;
    out.id = id;
    out.layer = hdr[0] <= 2 ? hdr[0] : 0;
    return true;
  }

  bool remove(const String &id) {
    if (!begin() || id.isEmpty()) return false;
    String path = "/fish/" + id + ".cfish";
    return LittleFS.exists(path) ? LittleFS.remove(path) : false;
  }
};
