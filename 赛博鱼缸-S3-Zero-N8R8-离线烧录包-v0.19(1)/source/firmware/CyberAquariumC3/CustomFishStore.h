#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <algorithm>
#include <cstring>
#include <vector>

/**
 * Dual-mode custom fish storage in the "spiffs" Flash partition via LittleFS:
 * - Legacy pixel sprites: /fish/<id>.cfish (20B header + 32x32 RGB565, 0x0000 transparent)
 * - Vector neon fish:     /fish/<id>.vfish (28B VFSH header + <=12 strokes + <=100 int8_t verts, <500B)
 */
class CustomFishStore {
 public:
  static constexpr int kSpriteSize = 32;
  static constexpr int kPixelCount = kSpriteSize * kSpriteSize;
  static constexpr int kMaxSaved = 24;
  static constexpr int kMaxVectorStrokes = 12;
  static constexpr int kMaxVectorVerts = 100;
  static constexpr size_t kMaxVfishBytes = 512;

  struct Meta {
    String id;
    String name;
    uint8_t layer = 0;  // 0=mid fish, 1=top jellyfish, 2=bottom crab/shrimp
    bool isVector = false;
  };

  struct LoadedSprite {
    String id;
    uint16_t pixels[kPixelCount]{};
    uint8_t layer = 0;
  };

  struct VectorStroke {
    uint16_t color565 = 0x3F5F;
    uint8_t styleByte = 0;  // bits 0..3: width, bit 4: closed, bit 5: fill, bits 6..7: glow
    uint8_t ptOffset = 0;
    uint8_t ptCount = 0;
  };

  struct LoadedVector {
    String id;
    uint8_t layer = 0;
    float coordRange = 100.0f;
    uint8_t strokeCount = 0;
    VectorStroke strokes[kMaxVectorStrokes]{};
    int8_t vx[kMaxVectorVerts]{};
    int8_t vy[kMaxVectorVerts]{};
  };

  bool ready = false;

  static uint16_t crc16Ccitt(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; ++i) {
      crc ^= static_cast<uint16_t>(data[i]) << 8;
      for (int b = 0; b < 8; ++b) {
        crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021) : static_cast<uint16_t>(crc << 1);
      }
    }
    return crc;
  }

  static bool parseVfish(const uint8_t *buf, size_t len, LoadedVector &out, String *outName = nullptr) {
    if (!buf || len < 28 || len > kMaxVfishBytes) return false;
    if (buf[0] != 'V' || buf[1] != 'F' || buf[2] != 'S' || buf[3] != 'H') return false;
    if (buf[4] != 1) return false;  // version 1
    const uint8_t layer = buf[6] <= 2 ? buf[6] : 0;
    const uint8_t strokeCount = buf[7];
    if (strokeCount == 0 || strokeCount > kMaxVectorStrokes) return false;

    const uint16_t rangeX10 = static_cast<uint16_t>(buf[8] | (buf[9] << 8));
    const uint16_t expectedCrc = static_cast<uint16_t>(buf[26] | (buf[27] << 8));
    if (crc16Ccitt(buf + 28, len - 28) != expectedCrc) return false;

    size_t off = 28;
    uint8_t totalVerts = 0;
    for (uint8_t s = 0; s < strokeCount; ++s) {
      if (off + 4 > len) return false;
      const uint16_t c565 = static_cast<uint16_t>(buf[off] | (buf[off + 1] << 8));
      const uint8_t styleByte = buf[off + 2];
      const uint8_t ptCount = buf[off + 3];
      off += 4;
      if (ptCount < 2 || totalVerts + ptCount > kMaxVectorVerts) return false;
      if (off + static_cast<size_t>(ptCount) * 2 > len) return false;

      out.strokes[s] = {c565, styleByte, totalVerts, ptCount};
      for (uint8_t k = 0; k < ptCount; ++k) {
        out.vx[totalVerts + k] = static_cast<int8_t>(buf[off++]);
        out.vy[totalVerts + k] = static_cast<int8_t>(buf[off++]);
      }
      totalVerts = static_cast<uint8_t>(totalVerts + ptCount);
    }
    if (off != len) return false;

    out.layer = layer;
    out.coordRange = (rangeX10 >= 200 && rangeX10 <= 3000) ? (rangeX10 / 10.0f) : 100.0f;
    out.strokeCount = strokeCount;
    if (outName) {
      char nbuf[17]{};
      memcpy(nbuf, buf + 10, 16);
      *outName = String(nbuf);
    }
    return true;
  }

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
        m.isVector = false;
        uint8_t hdr[20]{};
        if (f.read(hdr, sizeof(hdr)) == sizeof(hdr)) {
          m.layer = hdr[0] <= 2 ? hdr[0] : 0;
          char nbuf[19]{};
          memcpy(nbuf, hdr + 1, 18);
          m.name = String(nbuf);
          if (m.name.isEmpty()) m.name = m.id;
          out.push_back(m);
        }
      } else if (fname.endsWith(".vfish")) {
        Meta m;
        m.id = fname.substring(0, fname.length() - 6);
        m.isVector = true;
        uint8_t hdr[28]{};
        if (f.read(hdr, sizeof(hdr)) == sizeof(hdr) &&
            hdr[0] == 'V' && hdr[1] == 'F' && hdr[2] == 'S' && hdr[3] == 'H') {
          m.layer = hdr[6] <= 2 ? hdr[6] : 0;
          char nbuf[17]{};
          memcpy(nbuf, hdr + 10, 16);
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

    String vpath = "/fish/" + id + ".vfish";
    if (LittleFS.exists(vpath)) LittleFS.remove(vpath);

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

  bool saveVector(const String &id, const uint8_t *vfishBytes, size_t len) {
    if (!begin() || id.isEmpty() || !vfishBytes) return false;
    LoadedVector check;
    if (!parseVfish(vfishBytes, len, check)) return false;

    auto existing = list();
    bool exists = false;
    for (const auto &m : existing) {
      if (m.id == id) { exists = true; break; }
    }
    if (!exists && static_cast<int>(existing.size()) >= kMaxSaved) return false;

    String cpath = "/fish/" + id + ".cfish";
    if (LittleFS.exists(cpath)) LittleFS.remove(cpath);

    String path = "/fish/" + id + ".vfish";
    File f = LittleFS.open(path, "w");
    if (!f) return false;
    const size_t w = f.write(vfishBytes, len);
    f.close();
    return w == len;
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

  bool loadVector(const String &id, LoadedVector &out) {
    if (!begin() || id.isEmpty()) return false;
    String path = "/fish/" + id + ".vfish";
    File f = LittleFS.open(path, "r");
    if (!f) return false;
    const size_t sz = f.size();
    if (sz < 28 || sz > kMaxVfishBytes) { f.close(); return false; }
    uint8_t buf[kMaxVfishBytes];
    const size_t r = f.read(buf, sz);
    f.close();
    if (r != sz) return false;
    if (!parseVfish(buf, sz, out)) return false;
    out.id = id;
    return true;
  }

  bool remove(const String &id) {
    if (!begin() || id.isEmpty()) return false;
    bool removed = false;
    String cpath = "/fish/" + id + ".cfish";
    String vpath = "/fish/" + id + ".vfish";
    if (LittleFS.exists(cpath)) removed = LittleFS.remove(cpath) || removed;
    if (LittleFS.exists(vpath)) removed = LittleFS.remove(vpath) || removed;
    return removed;
  }
};
