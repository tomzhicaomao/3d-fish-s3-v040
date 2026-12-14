#pragma once
#include <cstring>
#include "DandelionArt.h"

// ESP32 maps const Flash data into address space. Reuse the existing framebuffer.
template<class Canvas>
void renderDandelionScene(Canvas &canvas) {
  std::memcpy(canvas.getBuffer(), dandelion::kPixels, sizeof(dandelion::kPixels));
}
