#pragma once
#include <cstring>
#include "CosmosScene.h"
#include "SolarSystemArt.h"
namespace solar {
struct Pose {int x,y,depth;unsigned phase;};
inline Pose planetPose(uint32_t time,unsigned index){
 static constexpr unsigned radius[]={25,34,43,52,65,78,90,101};
 static constexpr unsigned turns[]={16,12,9,7,4,3,2,1};
 static constexpr unsigned initial[]={6000,34000,15000,48000,27000,57000,9000,39000};
 const uint32_t clock=time%kLoopMs;
 const uint16_t angle=uint16_t(uint64_t(clock)*turns[index]*65536/kLoopMs+initial[index]);
 const int x=int(int64_t(radius[index])*cosmos::sine(uint16_t(angle+16384))*256/32767);
 const int y=int(int64_t(radius[index])*cosmos::sine(angle)*179/32767);
 return {108*256+int((int64_t(x)*30802+int64_t(y)*11207)/32768),
         108*256+int((-int64_t(x)*11207+int64_t(y)*30802)/32768),y,
         unsigned(uint64_t(clock)*(index<4?8:4)*4096/kLoopMs)&4095};
}
inline void drawPlanet(uint16_t *pixels,const Pose &pose,unsigned index){
 const unsigned frame=pose.phase>>8,next=(frame+1)&15,blend=pose.phase&255;
 const int px=pose.x>>8,py=pose.y>>8;
 const unsigned fx=pose.x&255,fy=pose.y&255;
 const unsigned weights[]={(256-fx)*(256-fy),fx*(256-fy),(256-fx)*fy,fx*fy};
 constexpr unsigned denominator=255u*65536u;
 const unsigned base=index*16*kTile*kTile,alphaBase=index*kTile*kTile;
 for(int row=1;row<kTile;++row)for(int col=1;col<kTile;++col){
  const int x=px+col-15,y=py+row-15;if(x<0||x>=216||y<0||y>=216)continue;
  const unsigned at=row*kTile+col,neighbors[]={at,at-1,at-kTile,at-kTile-1};
  unsigned a=0,r=0,g=0,b=0;
  for(unsigned j=0;j<4;++j){
   const unsigned coverage=unsigned(kPlanetAlpha[alphaBase+neighbors[j]])*weights[j];
   if(!coverage)continue;
   const uint16_t c=cosmos::mix(kPlanetColors[base+frame*kTile*kTile+neighbors[j]],
                              kPlanetColors[base+next*kTile*kTile+neighbors[j]],blend);
   a+=coverage;r+=(c>>11)*coverage;g+=((c>>5)&63)*coverage;b+=(c&31)*coverage;
  }
  if(!a)continue;
  const uint16_t behind=pixels[y*216+x];const unsigned inverse=denominator-a;
  r=(r+(behind>>11)*inverse+denominator/2)/denominator;
  g=(g+((behind>>5)&63)*inverse+denominator/2)/denominator;
  b=(b+(behind&31)*inverse+denominator/2)/denominator;
  pixels[y*216+x]=uint16_t((r<<11)|(g<<5)|b);
 }
}
inline void drawSun(uint16_t *pixels,uint32_t time){
 const unsigned pulse=unsigned(cosmos::sine(uint16_t(uint64_t(time%kLoopMs)*12*65536/kLoopMs))+32767)*22/65534;
 for(const auto &s:kSun){
  const unsigned a=s.alpha<200?unsigned(s.alpha)*(220+pulse)/255:s.alpha;
  cosmos::put(pixels,(108+s.y)*216+108+s.x,s.color,a);
 }
}
// Layers are exposed for deterministic native visibility/occlusion checks.
inline void render(uint16_t *pixels,uint32_t time,unsigned layers=7){
 std::memset(pixels,0,216*216*sizeof(uint16_t));
 if(layers&1){
  for(unsigned i=0;i<28;++i){
   const unsigned x=6+(i*73+19)%204,y=6+(i*41+17)%204;
   const unsigned light=75+unsigned(cosmos::sine(uint16_t(uint64_t(time%kLoopMs)*(2+i%3)*65536/kLoopMs+i*1701))+32767)*45/65534;
   cosmos::put(pixels,y*216+x,0xb6bf,light);
  }
  for(const auto &s:kOrbit)cosmos::put(pixels,s.offset,0x62d3,s.alpha);
 }
 Pose poses[8];unsigned order[8];
 for(unsigned i=0;i<8;++i){poses[i]=planetPose(time,i);order[i]=i;}
 for(unsigned i=1;i<8;++i){const unsigned key=order[i];unsigned j=i;while(j&&poses[order[j-1]].depth>poses[key].depth){order[j]=order[j-1];--j;}order[j]=key;}
 bool sunDrawn=false;
 for(unsigned i:order){
  if(!sunDrawn&&poses[i].depth>=0){if(layers&2)drawSun(pixels,time);sunDrawn=true;}
  if(layers&4)drawPlanet(pixels,poses[i],i);
 }
 if(!sunDrawn&&(layers&2))drawSun(pixels,time);
}
class Scene {
 public:uint32_t timeMs=0;
 void update(uint32_t elapsed){timeMs=(timeMs+elapsed%kLoopMs)%kLoopMs;}
 template<class Canvas>void render(Canvas &canvas)const{solar::render(canvas.getBuffer(),timeMs);}
};
} // namespace solar
