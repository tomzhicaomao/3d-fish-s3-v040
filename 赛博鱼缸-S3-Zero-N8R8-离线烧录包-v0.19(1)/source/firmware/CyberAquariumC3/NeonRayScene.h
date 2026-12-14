#pragma once
#include "Aquarium.h"

struct RayPoint { float x, y; };

struct RayPose {
  float x, y, headingSin, headingCos, bankSin, bankCos, stroke, amplitude, phaseBias, tailBend;
};

inline RayPose rayPose(const Aquarium &world) {
  const auto &swim = world.ray;
  const auto &fish = world.fish[0];
  const float roll = swim.bank + .055f * std::sin(swim.stroke - .7f);
  const float glide = std::sin(swim.time * .81f);
  return {fish.x, fish.y + 1.1f * std::sin(swim.stroke - 1.15f),
          std::sin(swim.heading), std::cos(swim.heading), std::sin(roll), std::cos(roll),
          swim.stroke, 15.6f + 1.8f * glide, .17f + .14f * glide, swim.bank};
}

inline RayPoint projectRayPoint(RayPoint point, const RayPose &pose) {
  // The wave travels out along the span and back across the chord.
  const float span = std::max(0.0f, (std::fabs(point.x) - 5) / 49);
  const float bend = span * span * (3 - 2 * span);
  const float phase = pose.stroke - 1.9f * span - .067f * point.y;
  const float lift = (pose.amplitude + .13f * point.y) * bend *
                     std::sin(phase + std::copysign(pose.phaseBias, point.x));
  const float width = point.x * (1 - .065f * bend) * pose.bankCos;
  const float height = lift - point.x * pose.bankSin;
  return {pose.x + width * pose.headingCos - point.y * pose.headingSin,
          pose.y + Aquarium::kRayDepth * (width * pose.headingSin + point.y * pose.headingCos)
                 - .78f * height};
}

constexpr uint16_t neonRgb(int r, int g, int b) {
  return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

// The nine RGB565 levels cover a subpixel line and its low-intensity halo.
struct NeonStroke {
  uint16_t shade[9]{};
  uint16_t halo;
  constexpr explicit NeonStroke(uint16_t color) : halo(scale(color, 2)) {
    constexpr int response[] = {0, 6, 8, 10, 11, 13, 14, 15, 16};
    for (int i = 1; i <= 8; ++i) {
      shade[i] = scale(color, response[i]);
    }
  }

 private:
  static constexpr uint16_t scale(uint16_t color, int level) {
    return (((color >> 11) * level / 16) << 11) |
           ((((color >> 5) & 63) * level / 16) << 5) |
           ((color & 31) * level / 16);
  }
};

template<class Canvas>
class NeonPainter {
 public:
  explicit NeonPainter(Canvas &canvas) : canvas_(canvas) {}

  void dot(RayPoint point, const NeonStroke &ink) {
    const int x = static_cast<int>(std::lround(point.x));
    const int y = static_cast<int>(std::lround(point.y));
    blend(x - 1, y, ink.halo);
    blend(x + 1, y, ink.halo);
    blend(x, y - 1, ink.halo);
    blend(x, y + 1, ink.halo);
    blend(x, y, ink.shade[8]);
  }

  void line(RayPoint a, RayPoint b, const NeonStroke &ink) {
    constexpr int unit = 256;
    const bool steep = std::fabs(a.y - b.y) > std::fabs(a.x - b.x);
    if (steep) {
      std::swap(a.x, a.y);
      std::swap(b.x, b.y);
    }
    if (a.x > b.x) std::swap(a, b);

    const int major = static_cast<int>(std::lround(a.x * unit));
    const int run = static_cast<int>(std::lround(b.x * unit)) - major;
    const int minor = static_cast<int>(std::lround(a.y * unit));
    const int rise = static_cast<int>(std::lround(b.y * unit)) - minor;
    const int start = (major + unit / 2) / unit;
    const int end = (major + run + unit / 2) / unit;
    const int slope = run == 0 ? 0 : rise * unit / run;
    int fraction = minor + (start * unit - major) * slope / unit;
    for (int column = start; column <= end; ++column) {
      const int row = fraction >> 8;
      const int coverage = ((fraction & 255) + 16) >> 5;
      const uint16_t halo = ink.halo;
      const uint16_t low = std::max(halo, ink.shade[8 - coverage]);
      const uint16_t high = std::max(halo, ink.shade[coverage]);
      if (steep) {
        blend(row - 1, column, halo);
        blend(row, column, low);
        blend(row + 1, column, high);
        blend(row + 2, column, halo);
      } else {
        blend(column, row - 1, halo);
        blend(column, row, low);
        blend(column, row + 1, high);
        blend(column, row + 2, halo);
      }
      fraction += slope;
    }
  }

  template<class Project>
  void curve(RayPoint a, RayPoint b, RayPoint c, RayPoint d, const NeonStroke &ink,
             int steps, const Project &project) {
    RayPoint last = project(a);
    for (int i = 1; i <= steps; ++i) {
      const float t = static_cast<float>(i) / steps, u = 1 - t;
      const float w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t, w3 = t * t * t;
      const RayPoint point = project({w0 * a.x + w1 * b.x + w2 * c.x + w3 * d.x,
                                      w0 * a.y + w1 * b.y + w2 * c.y + w3 * d.y});
      line(last, point, ink);
      last = point;
    }
  }

  void bubble(RayPoint center, float radius, const NeonStroke &ink) {
    static constexpr RayPoint ring[] = {{1,0},{.707f,.707f},{0,1},{-.707f,.707f},
                                        {-1,0},{-.707f,-.707f},{0,-1},{.707f,-.707f},{1,0}};
    RayPoint last{center.x + radius, center.y};
    for (int i = 1; i < 9; ++i) {
      const RayPoint next{center.x + ring[i].x * radius, center.y + ring[i].y * radius};
      line(last, next, ink);
      last = next;
    }
  }

 private:
  Canvas &canvas_;

  void blend(int x, int y, uint16_t color) {
    if (!color || x < 0 || x >= Aquarium::kSize || y < 0 || y >= Aquarium::kSize) return;
    const uint16_t old = canvas_.getPixel(x, y);
    // Preserve a bright core where several translucent lines meet.
    const uint16_t combined = (std::max(old >> 11, color >> 11) << 11) |
        (std::max((old >> 5) & 63, (color >> 5) & 63) << 5) | std::max(old & 31, color & 31);
    if (combined != old) canvas_.drawPixel(x, y, combined);
  }
};

template<class Canvas>
void drawNeonRay(NeonPainter<Canvas> &pen, const RayPose &pose, float chew) {
  static constexpr NeonStroke leading{neonRgb(150, 255, 235)};
  static constexpr NeonStroke tip{neonRgb(125, 238, 249)};
  static constexpr NeonStroke trailing{neonRgb(93, 205, 242)};
  static constexpr NeonStroke body{neonRgb(69, 158, 177)};
  static constexpr NeonStroke finLight{neonRgb(32, 90, 103)};
  static constexpr NeonStroke eyes{neonRgb(222, 255, 241)};
  static constexpr NeonStroke mouth{neonRgb(90, 190, 210)};
  static constexpr NeonStroke tailInk[] = {NeonStroke(neonRgb(67, 173, 205)),
                                           NeonStroke(neonRgb(55, 135, 172)),
                                           NeonStroke(neonRgb(42, 99, 136))};

  RayPoint last = projectRayPoint({0,24}, pose);
  for (int i = 1; i <= 21; ++i) {
    const float u = i / 21.0f;
    // Base stays attached while the tail tip follows the previous stroke and turn.
    const float x = u * u * (8.4f * std::sin(pose.stroke - 3.3f * u) - 22 * pose.tailBend);
    const RayPoint next = projectRayPoint({x, 24 + 34 * u}, pose);
    pen.line(last, next, tailInk[(i - 1) / 7]);
    last = next;
  }

  for (int side : {-1, 1}) {
    const auto project = [&](RayPoint point) {
      point.x *= side;
      return projectRayPoint(point, pose);
    };
    // Rounded leading edge, curled tip and concave trailing edge form one silhouette.
    pen.curve({8,-19}, {18,-21}, {35,-20}, {48,-12}, leading, 14, project);
    pen.curve({48,-12}, {53,-9}, {55,-7}, {51,-2}, tip, 7, project);
    pen.curve({51,-2}, {43,8}, {26,21}, {12,16}, trailing, 16, project);
    pen.curve({12,16}, {7,14}, {10,25}, {0,24}, tip, 8, project);
    pen.curve({8,-19}, {8,-24}, {7,-28}, {4,-27}, leading, 7, project);
    pen.curve({4,-27}, {2,-27}, {2,-22}, {3,-21}, leading, 6, project);

    pen.curve({10,-13}, {19,-18}, {34,-13}, {41,-9}, finLight, 13, project);
    pen.curve({5,-14}, {12,-8}, {11,9}, {3,17}, body, 12, project);
    pen.dot(project({6.6f,-16.8f}), eyes);
  }
  const auto project = [&](RayPoint point) { return projectRayPoint(point, pose); };
  pen.curve({-3,-21}, {-1,-19}, {1,-19}, {3,-21}, leading, 6, project);
  const float open = chew > 0 ? 3.3f * std::sin(chew * 8.97598f) : 0;
  pen.curve({-2.8f,-17}, {-1,-16 + open}, {1,-16 + open}, {2.8f,-17}, mouth, 6, project);
}

template<class Canvas>
void renderNeonRayScene(Canvas &canvas, const Aquarium &world) {
  static constexpr NeonStroke bubbleInk{neonRgb(42, 128, 143)};
  static constexpr NeonStroke grass[] = {NeonStroke(neonRgb(29, 113, 86)),
                                         NeonStroke(neonRgb(47, 144, 102))};
  static constexpr NeonStroke bell{neonRgb(145, 104, 200)};
  static constexpr NeonStroke strands{neonRgb(87, 64, 139)};
  static constexpr NeonStroke pellet{neonRgb(255, 185, 100)};
  const auto screen = [](RayPoint point) { return point; };
  canvas.fillScreen(0);
  NeonPainter<Canvas> pen(canvas);

  for (int i = 0; i < 7; ++i) {
    const float progress = std::fmod(i * 27 + world.time * (1.25f + .13f * i), 178.0f);
    const int x = 17 + (i * 59) % 178 + static_cast<int>(std::sin(world.time * .47f + i) * 2.5f);
    const int color = static_cast<int>(15 + 12 * (1 + std::sin(world.time * 1.1f + i)));
    canvas.drawPixel(x, 18 + static_cast<int>(progress), neonRgb(color, color + 10, color + 6));
  }
  for (int i = 0; i < 4; ++i) {
    const auto &bubble = world.bubbles[i];
    if (bubble.y < 9 || bubble.y > 205) continue;
    const float drift = std::sin(world.time * .72f + bubble.y * .055f);
    pen.bubble({bubble.x + drift, bubble.y}, 1.6f + i % 3 * .65f, bubbleInk);
  }

  for (int i = 0; i < 3; ++i) {
    const float base = 171.0f + i * 8;
    const float length = i == 1 ? 41 : 27 + i * 2;
    const float lean = std::sin(world.time * .92f - i * .67f) * 5 + i * 3 - 3;
    pen.curve({base,201}, {base-4,201-length*.28f}, {base+2+lean*.7f,201-length*.68f},
              {base+lean,201-length}, grass[i % 2], 15, screen);
  }

  // The little bell contracts as its tentacles trail behind the pulse.
  const float pulse = std::sin(world.time * 2.05f);
  const float jellyX = 34 + 4 * std::sin(world.time * .56f);
  const float jellyY = 132 - 9 * std::sin(world.time * .37f) - 1.8f * pulse;
  const float width = 7.8f + 1.2f * pulse, rise = 8.8f - 1.3f * pulse;
  pen.curve({jellyX-width,jellyY}, {jellyX-width,jellyY-rise}, {jellyX+width,jellyY-rise},
            {jellyX+width,jellyY}, bell, 16, screen);
  pen.curve({jellyX-width,jellyY}, {jellyX-6,jellyY+2}, {jellyX+6,jellyY+2},
            {jellyX+width,jellyY}, strands, 8, screen);
  for (int i = 0; i < 3; ++i) {
    const float root = jellyX + (i - 1) * 4.3f;
    const float length = 12.0f + (i == 1 ? 4 : 0) + 1.2f * pulse;
    const float bend = std::sin(world.time * 2.05f - 1.6f + i * .75f) * 3;
    pen.curve({root,jellyY+1}, {root+bend*.5f,jellyY+4}, {root-bend,jellyY+length*.7f},
              {root+bend,jellyY+length}, strands, 10, screen);
  }

  for (const auto &food : world.food) {
    if (food.active) pen.dot({food.x, food.y}, pellet);
  }
  drawNeonRay(pen, rayPose(world), world.fish[0].chew);
}
