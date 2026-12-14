#pragma once
#include <cstring>
#include "CosmosArt.h"
namespace cosmos {
inline int sine(uint16_t a){unsigned i=a>>8,f=a&255;return (int(kSin[i])*(256-int(f))+int(kSin[(i+1)&255])*int(f))/256;}
inline uint16_t mix(uint16_t a,uint16_t b,unsigned f){
 unsigned r=((a>>11)*(256-f)+(b>>11)*f)>>8;
 unsigned g=(((a>>5)&63)*(256-f)+((b>>5)&63)*f)>>8;
 unsigned blue=((a&31)*(256-f)+(b&31)*f)>>8;
 return (r<<11)|(g<<5)|blue;
}
inline uint16_t lit(uint16_t c,unsigned light){return ((((c>>11)*light/255)&31)<<11)|(((((c>>5)&63)*light/255)&63)<<5)|((c&31)*light/255);}
inline void put(uint16_t *p,int at,uint16_t c,unsigned a){p[at]=a>=255?c:mix(p[at],c,a);}
struct MoonPose {int x,y;bool front;uint16_t spin;uint8_t fractionX=0,fractionY=0;};
inline MoonPose moonPose(uint32_t time,unsigned index){
 static constexpr unsigned turns[]={4,3,2},phases[]={21000,5700,44500};
 static constexpr int major[]={94,89,96},minor[]={24,36,46};
 const uint32_t clock=time%kLoopMs;
 const uint16_t angle=uint16_t(uint64_t(clock)*turns[index]*65536/kLoopMs+phases[index]);
 // Keep Q8 precision through both the orbit and projected-plane rotation.
 const int x=int(int64_t(major[index])*sine(uint16_t(angle+16384))*256/32767);
 const int y=int(int64_t(minor[index])*sine(angle)*256/32767);
 const int screenX=108*256+int((int64_t(x)*30591+int64_t(y)*11743)/32768);
 const int screenY=106*256+int((-int64_t(x)*11743+int64_t(y)*30591)/32768);
 return {screenX>>8,screenY>>8,sine(angle)>=0,
         uint16_t(uint64_t(clock)*(8-index*2)*65536/kLoopMs),
         uint8_t(screenX&255),uint8_t(screenY&255)};
}
inline void drawMoon(uint16_t *pixels,const MoonPose &pose,unsigned index){
 static constexpr uint16_t colors[]={0xdedf,0xeed5,0xc65d};
 // A small transparent tile, not another full framebuffer. Its one-pixel border
 // supports inverse bilinear sampling, avoiding both whole-pixel snapping and
 // the changing brightness caused by compositing overlapping forward splats.
 uint16_t tile[15*15]={};
 uint8_t alpha[15*15]={};
 for(unsigned sample=kMoonOffsets[index];sample<kMoonOffsets[index+1];++sample){
  const auto &s=kMoon[sample];
  uint16_t u=uint16_t((unsigned(s.u)<<8)+pose.spin);
  unsigned col=u>>10,f=(u>>2)&255;
  int a=kMoonTexture[s.v*64+col],b=kMoonTexture[s.v*64+((col+1)&63)];
  unsigned shade=((a*(256-int(f))+b*int(f))>>8)*s.shade/255;
  const unsigned at=(s.y+7)*15+s.x+7;
  tile[at]=lit(colors[index],shade);alpha[at]=s.coverage;
 }
 const unsigned fx=pose.fractionX,fy=pose.fractionY;
 const unsigned weights[]={(256-fx)*(256-fy),fx*(256-fy),(256-fx)*fy,fx*fy};
 constexpr unsigned denominator=255u*65536u;
 for(int row=1;row<15;++row)for(int col=1;col<15;++col){
  const int x=pose.x+col-7,y=pose.y+row-7;
  if(x<0||x>=216||y<0||y>=216)continue;
  const unsigned at=row*15+col;
  const unsigned samples[]={at,at-1,at-15,at-16};
  unsigned a=0,r=0,g=0,b=0;
  for(unsigned i=0;i<4;++i){
   const unsigned coverage=unsigned(alpha[samples[i]])*weights[i];
   const uint16_t color=tile[samples[i]];
   a+=coverage;r+=(color>>11)*coverage;g+=((color>>5)&63)*coverage;b+=(color&31)*coverage;
  }
  if(!a)continue;
  const uint16_t behind=pixels[y*216+x];
  const unsigned inverse=denominator-a;
  r=(r+(behind>>11)*inverse+denominator/2)/denominator;
  g=(g+((behind>>5)&63)*inverse+denominator/2)/denominator;
  b=(b+(behind&31)*inverse+denominator/2)/denominator;
  pixels[y*216+x]=uint16_t((r<<11)|(g<<5)|b);
 }
}
inline void drawRings(uint16_t *pixels,uint16_t phase,bool front){
 for(const auto &s:kRings){
  if(bool(s.front)!=front)continue;
  uint16_t angle=uint16_t((unsigned(s.angle)<<8)-phase*(s.radius<100?4:3));
  int flow=sine(uint16_t(angle*3+s.radius*167)),fine=sine(uint16_t(angle*7-s.radius*193));
  unsigned light=unsigned(232+flow*12/32767+fine*6/32767);
  put(pixels,s.offset,lit(s.color,light),s.coverage);
 }
}
// Layer mask also lets host checks exercise each moving layer independently.
inline void render(uint16_t *pixels,uint32_t time,unsigned layers=7){
 std::memset(pixels,0,216*216*sizeof(uint16_t));
 uint16_t phase=uint16_t(uint64_t(time%kLoopMs)*65536/kLoopMs);
 MoonPose moons[3];
 for(unsigned i=0;i<3;++i){moons[i]=moonPose(time,i);if((layers&4)&&!moons[i].front)drawMoon(pixels,moons[i],i);}
 if(layers&2)drawRings(pixels,phase,false);
 if(layers&1)for(const auto &s:kSphere){
  uint16_t u=uint16_t((unsigned(s.u)<<8)+phase*2);unsigned col=u>>8,f=u&255;
  uint16_t color=mix(kTexture[s.v*256+col],kTexture[s.v*256+((col+1)&255)],f);
  put(pixels,s.offset,lit(color,s.shade),s.coverage);
 }
 if(layers&2)drawRings(pixels,phase,true);
 for(unsigned i=0;i<3;++i)if((layers&4)&&moons[i].front)drawMoon(pixels,moons[i],i);
}
class Scene {
 public:
 uint32_t timeMs=0;
 void update(uint32_t elapsedMs){timeMs=(timeMs+elapsedMs%kLoopMs)%kLoopMs;}
 template<class Canvas>void render(Canvas &canvas)const{cosmos::render(canvas.getBuffer(),timeMs);}
};
} // namespace cosmos
