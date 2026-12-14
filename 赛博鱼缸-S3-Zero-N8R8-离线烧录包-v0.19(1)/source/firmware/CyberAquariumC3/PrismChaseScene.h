#pragma once
#include <algorithm>
#include <miniz.h>
#if defined(AQUARIUM_C3_SCENE_TEST)
#include "PrismChaseC3Art.h"
#else
#include "PrismChaseArt.h"
#endif

namespace prismChase {
#if defined(AQUARIUM_C3_SCENE_TEST)
constexpr unsigned kRenderSize=prismChaseArt::kFrameSize;
#else
constexpr unsigned kRenderSize=240;
#endif
constexpr uint32_t kLoopMs=prismChaseArt::kFrameMs*prismChaseArt::kFrameCount;

class Scene {
 public:
  void update(uint32_t elapsed) { timeMs_=(timeMs_+elapsed%kLoopMs)%kLoopMs; }
  bool hasNewFrame() const { return frameIndex()!=renderedFrame_; }

  void render(uint16_t *pixels) {
    using namespace prismChaseArt;
    constexpr size_t pixelsPerFrame=kRenderSize*kRenderSize;
    const auto frame=frameIndex();
    const auto offset=kOffsets[frame];
    size_t inputSize=kOffsets[frame+1]-offset;
    size_t outputSize=pixelsPerFrame;
    auto *indices=reinterpret_cast<uint8_t *>(pixels);
    tinfl_init(&inflater_);
    const auto status=tinfl_decompress(&inflater_,reinterpret_cast<const uint8_t *>(kData)+offset,
      &inputSize,indices,indices,&outputSize,
      TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    if(status!=TINFL_STATUS_DONE||outputSize!=pixelsPerFrame){
      std::fill_n(pixels,pixelsPerFrame,uint16_t(0));
      return;
    }
    renderedFrame_=frame;
    // Expand the palette indices into RGB565 in place, from the end.
    for(size_t i=pixelsPerFrame;i!=0;--i) pixels[i-1]=kPalette[indices[i-1]];
  }

 private:
  uint32_t frameIndex() const { return timeMs_/prismChaseArt::kFrameMs; }
  uint32_t timeMs_=0;
  uint32_t renderedFrame_=UINT32_MAX;
  tinfl_decompressor inflater_{};
};
}
