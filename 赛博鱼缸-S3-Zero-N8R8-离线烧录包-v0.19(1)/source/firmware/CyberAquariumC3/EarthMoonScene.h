#pragma once
#include <cstring>
#include "CosmosScene.h"
#include "EarthMoonArt.h"
namespace earthmoon {
inline cosmos::MoonPose moonPose(uint32_t time){
 const uint32_t clock=time%kLoopMs;
 const uint16_t phase=uint16_t(uint64_t(clock)*2*65536/kLoopMs+60075);
 const int x=int(int64_t(94)*cosmos::sine(uint16_t(phase+16384))*256/32767);
 const int y=int(int64_t(42)*cosmos::sine(phase)*256/32767);
 const int sx=106*256+int((int64_t(x)*31498+int64_t(y)*9032)/32768);
 const int sy=110*256+int((-int64_t(x)*9032+int64_t(y)*31498)/32768);
 return {sx>>8,sy>>8,cosmos::sine(phase)>=0,uint16_t(uint64_t(clock)*65536/kLoopMs),uint8_t(sx&255),uint8_t(sy&255)};
}
inline uint16_t add(uint16_t a,uint16_t b){
 unsigned r=(a>>11)+(b>>11),g=((a>>5)&63)+((b>>5)&63),blue=(a&31)+(b&31);
 return uint16_t(((r>31?31:r)<<11)|((g>63?63:g)<<5)|(blue>31?31:blue));
}
inline uint16_t sample256(const uint16_t *tex,uint16_t u,unsigned row){
 unsigned x=u>>8,f=u&255;return cosmos::mix(tex[row*256+x],tex[row*256+((x+1)&255)],f);
}
inline uint16_t sample128(const uint16_t *tex,uint16_t u,unsigned row){
 u>>=1;unsigned x=u>>8,f=u&255;return cosmos::mix(tex[row*128+x],tex[row*128+((x+1)&127)],f);
}
template<unsigned Width,unsigned Height>
inline uint16_t sampleMap(const uint16_t *tex,uint16_t u,uint16_t v){
 const unsigned ux=unsigned(u)*Width,vy=unsigned(v)*(Height-1);
 const unsigned x=ux>>16,y=vy>>16,fx=(ux>>8)&255,fy=(vy>>8)&255;
 const unsigned nextX=(x+1)&(Width-1),nextY=y+1<Height?y+1:y;
 return cosmos::mix(cosmos::mix(tex[y*Width+x],tex[y*Width+nextX],fx),
                    cosmos::mix(tex[nextY*Width+x],tex[nextY*Width+nextX],fx),fy);
}
inline unsigned sampleCloud(uint16_t u,uint16_t v){
 const unsigned ux=unsigned(u)*256,vy=unsigned(v)*127;
 const unsigned x=ux>>16,y=vy>>16,fx=(ux>>8)&255,fy=(vy>>8)&255;
 const unsigned nx=(x+1)&255,ny=y<127?y+1:y;
 const unsigned a=(unsigned(kClouds[y*256+x])*(256-fx)+unsigned(kClouds[y*256+nx])*fx)>>8;
 const unsigned b=(unsigned(kClouds[ny*256+x])*(256-fx)+unsigned(kClouds[ny*256+nx])*fx)>>8;
 return (a*(256-fy)+b*fy)>>8;
}
inline void drawMoon(uint16_t *pixels,const cosmos::MoonPose &pose){
 // A small transparent tile, not another full framebuffer. Its one-pixel border
 // supports inverse bilinear sampling, avoiding both whole-pixel snapping and
 // the changing brightness caused by compositing overlapping forward splats.
 uint16_t tile[19*19]={};
 uint8_t alpha[19*19]={};
 for(unsigned sample=0;sample<sizeof(kMoon)/sizeof(kMoon[0]);++sample){
  const auto &s=kMoon[sample];
  uint16_t u=uint16_t((unsigned(s.u)<<8)+pose.spin);
  unsigned col=u>>10,f=(u>>2)&255;
  const uint16_t color=cosmos::mix(kMoonTexture[s.v*64+col],kMoonTexture[s.v*64+((col+1)&63)],f);
  const unsigned at=(s.y+9)*19+s.x+9;
  tile[at]=cosmos::lit(color,s.shade);alpha[at]=s.coverage;
 }
 const unsigned fx=pose.fractionX,fy=pose.fractionY;
 const unsigned weights[]={(256-fx)*(256-fy),fx*(256-fy),(256-fx)*fy,fx*fy};
 constexpr unsigned denominator=255u*65536u;
 for(int row=1;row<19;++row)for(int col=1;col<19;++col){
  const int x=pose.x+col-9,y=pose.y+row-9;
  if(x<0||x>=216||y<0||y>=216)continue;
  const unsigned at=row*19+col;
  const unsigned samples[]={at,at-1,at-19,at-20};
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

// Layer bits: surface/night lights, independently drifting clouds, atmosphere, Moon.
inline void render(uint16_t *pixels,uint32_t time,unsigned layers=15){
 std::memset(pixels,0,216*216*sizeof(uint16_t));
 const auto pose=moonPose(time);
 if((layers&8)&&!pose.front)drawMoon(pixels,pose);
 const uint32_t clock=time%kLoopMs;
 const uint16_t spin=uint16_t(uint64_t(clock)*2*65536/kLoopMs);
 const uint16_t clouds=uint16_t(uint64_t(clock)*3*65536/kLoopMs);
 for(const auto &s:kGlobe){
  const uint16_t u=uint16_t(s.u+spin+49152);
  const uint16_t cu=uint16_t(s.u+clouds+49152);
  const unsigned cloudAlpha=(layers&2)?sampleCloud(cu,s.v):0;
  if(layers&1){
   uint16_t color=cosmos::lit(sampleMap<512,256>(kDay,u,s.v),s.shade);
   color=add(color,cosmos::lit(sampleMap<128,64>(kNight,u,s.v),s.darkness));
   if(layers&2){
    const unsigned shadow=sampleCloud(uint16_t(cu+650),uint16_t(s.v>420?s.v-420:0));
    color=cosmos::lit(color,255-shadow*36/255);
   }
   cosmos::put(pixels,s.offset,color,s.coverage);
  }
  if(layers&2){
   const unsigned light=28+unsigned(s.shade)*227/255;
   const unsigned haze=sampleCloud(uint16_t(cu+1550),s.v)*24/255;
   cosmos::put(pixels,s.offset,cosmos::lit(0xdfff,light),haze*s.coverage/255);
   cosmos::put(pixels,s.offset,cosmos::lit(0xffff,light),cloudAlpha*s.coverage/255);
  }
 }
 if(layers&4)for(const auto &s:kHalo)cosmos::put(pixels,s.offset,s.color,s.alpha);
 if((layers&8)&&pose.front)drawMoon(pixels,pose);
}
class Scene {
 public:
 uint32_t timeMs=0;
 void update(uint32_t elapsedMs){timeMs=(timeMs+elapsedMs%kLoopMs)%kLoopMs;}
 template<class Canvas>void render(Canvas &canvas)const{earthmoon::render(canvas.getBuffer(),timeMs);}
};
} // namespace earthmoon
