#pragma once
#include <stdint.h>

namespace fullScreenFrame {
constexpr int kSceneSize=216;
constexpr int kScreenSize=240;

struct Sample { uint8_t first, weight; };
template<int SourceSize=kSceneSize,int TargetSize=kScreenSize>
constexpr Sample sample(int i) {
  const int center=(2*i+1)*SourceSize-TargetSize;
  if(center<=0)return {0,0};
  const int scale=2*TargetSize;
  const int first=center/scale;
  return {uint8_t(first),uint8_t(first==SourceSize-1?0:((center%scale)*16+TargetSize)/scale)};
}

inline uint16_t blend(uint16_t a,uint16_t b,unsigned w) {
  const unsigned inv=16-w;
  const uint32_t rb=((a&0xF81Fu)*inv+(b&0xF81Fu)*w+0x4008u)>>4;
  const uint32_t g=((a&0x07E0u)*inv+(b&0x07E0u)*w+0x0100u)>>4;
  return uint16_t((rb&0xF81Fu)|(g&0x07E0u));
}

inline uint16_t horizontal(const uint16_t *row,Sample x) {
  return x.weight?blend(row[x.first],row[x.first+1],x.weight):row[x.first];
}

// Read the original square in the prefix, expanding backwards in the same storage.
template<int SourceSize=kSceneSize,int TargetSize=kScreenSize>
inline void expand(uint16_t *pixels) {
  static_assert(SourceSize<TargetSize&&TargetSize<=256,"Expected a small square upscaling operation");
  Sample columns[TargetSize];
  for(int x=0;x<TargetSize;++x)columns[x]=sample<SourceSize,TargetSize>(x);
  for(int y=TargetSize-1;y>=0;--y) {
    const auto v=columns[y];
    const uint16_t *upper=pixels+v.first*SourceSize;
    const uint16_t *lower=upper+SourceSize;
    uint16_t *target=pixels+y*TargetSize;
    for(int x=TargetSize-1;x>=0;--x) {
      const auto h=columns[x];
      const uint16_t top=horizontal(upper,h);
      target[x]=v.weight?blend(top,horizontal(lower,h),v.weight):top;
    }
  }
}
}
