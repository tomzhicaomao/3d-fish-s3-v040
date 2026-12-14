#pragma once
#include <algorithm>
#include <cstdint>

// Bounded catch-up: do not turn 1 rendered second into 0.1 simulated seconds.
// Very long interruptions are explicitly counted instead of unbounded replay.
inline float simulationSeconds(uint32_t elapsedMs,bool completeScene){
 return std::min<uint32_t>(elapsedMs,completeScene?1000u:100u)*.001f;
}
struct FrameTiming {
 uint64_t sim=0,draw=0,spi=0,background=0,animals=0;
 uint32_t count=0,droppedMs=0;
 float simMs=0,drawMs=0,spiMs=0,backgroundMs=0,animalsMs=0;
 void record(uint32_t s,uint32_t d,uint32_t p,uint32_t b,uint32_t a){sim+=s;draw+=d;spi+=p;background+=b;animals+=a;++count;}
 void publish(){
  if(count){float scale=.001f/count;simMs=sim*scale;drawMs=draw*scale;spiMs=spi*scale;backgroundMs=background*scale;animalsMs=animals*scale;}
  sim=draw=spi=background=animals=0;count=0;
 }
};
