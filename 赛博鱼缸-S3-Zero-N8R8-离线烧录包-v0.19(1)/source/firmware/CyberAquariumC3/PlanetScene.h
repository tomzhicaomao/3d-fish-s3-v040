#pragma once
#include <cstring>
#include "CosmosScene.h"
#include "PlanetArt.h"

namespace planets {
inline const uint16_t* texture(unsigned index){
 switch(index){case 0:return kMercury;case 1:return kVenus;case 2:return kMars;
 case 3:return kJupiter;case 4:return kUranus;default:return kNeptune;}
}
inline uint16_t sample(const uint16_t* map,uint16_t u,uint16_t v){
 const unsigned ux=unsigned(u)*256,vy=unsigned(v)*127;
 const unsigned x=ux>>16,y=vy>>16,fx=(ux>>8)&255,fy=(vy>>8)&255;
 const unsigned nx=(x+1)&255,ny=y<127?y+1:y;
 return cosmos::mix(cosmos::mix(map[y*256+x],map[y*256+nx],fx),
                    cosmos::mix(map[ny*256+x],map[ny*256+nx],fx),fy);
}
inline bool hasRings(unsigned index){return index>=3&&index<6;}
inline void rings(uint16_t* pixels,uint16_t phase,bool front,unsigned index=4){
 for(const auto &s:kRings){
  if(bool(s.front)!=front)continue;
  const unsigned light=unsigned(224+cosmos::sine(uint16_t(s.angle*3-phase*2))*24/32767);
  unsigned alpha=s.alpha;
  uint16_t tint=0xaebc;
  if(index==3){alpha=alpha*40/100;tint=0xa512;}
  if(index==5){
   // A faint full ring plus brighter arcs, an artistic simplification of Neptune.
   alpha=alpha*(cosmos::sine(uint16_t(s.angle+phase))>28000?95:45)/100;tint=0x8d17;
  }
  cosmos::put(pixels,s.offset,cosmos::lit(tint,light),alpha);
 }
}

struct SatelliteDef {uint8_t major,minor;int8_t turns;uint16_t phase,tint;uint8_t size;};
// Representative major moons only; their radii, spacing and periods are display-scaled.
static constexpr SatelliteDef kSatellites[]={
 {89,25,4,5000,0xb48c,1}, {101,42,2,37000,0xa4b1,0}, // Phobos, Deimos
 {87,18,4,2000,0xfe70,1}, {92,29,3,18000,0xf79b,1}, // Io, Europa
 {97,40,2,37000,0xbd96,2}, {101,52,1,55000,0xa490,2}, // Ganymede, Callisto
 {87,27,-4,3000,0xce59,0}, {91,33,-3,14000,0xd6bb,1}, // Miranda, Ariel
 {95,40,-2,27000,0x9cb3,1}, {98,48,-1,41000,0xc639,2}, // Umbriel, Titania
 {101,57,-1,55000,0xbdd8,2}, // Oberon
 {100,63,-2,10500,0xef3b,2} // Triton, retrograde relative to Neptune
};
static constexpr uint8_t kMoonOffsets[]={0,0,0,2,6,11,12};
inline unsigned moonCount(unsigned index){return index<6?kMoonOffsets[index+1]-kMoonOffsets[index]:0;}
inline cosmos::MoonPose moonPose(uint32_t time,unsigned index,unsigned moon){
 const auto &s=kSatellites[kMoonOffsets[index]+moon];
 const uint16_t clock=uint16_t(uint64_t(time%kLoopMs)*65536/kLoopMs);
 const uint16_t phase=uint16_t(int(clock)*s.turns+s.phase);
 const int x=int(int64_t(s.major)*cosmos::sine(uint16_t(phase+16384))*256/32767);
 const int y=int(int64_t(s.minor)*cosmos::sine(phase)*256/32767);
 const int sx=107*256+128+int((int64_t(x)*31900+int64_t(y)*-7490)/32768);
 const int sy=107*256+128+int((-int64_t(x)*-7490+int64_t(y)*31900)/32768);
 return {sx>>8,sy>>8,cosmos::sine(phase)>=0,uint16_t(clock*2+s.phase),uint8_t(sx&255),uint8_t(sy&255)};
}
inline void drawMoon(uint16_t* pixels,const cosmos::MoonPose &pose,const SatelliteDef &moon){
 // A small inverse-sampled tile preserves subpixel motion; never round orbit centers.
 uint16_t tile[13*13]={};uint8_t alpha[13*13]={};
 for(unsigned i=kSatelliteOffsets[moon.size];i<kSatelliteOffsets[moon.size+1];++i){
  const auto &s=kSatellite[i];const uint16_t u=uint16_t((unsigned(s.u)<<8)+pose.spin);
  const unsigned col=u>>10,f=(u>>2)&255;
  const unsigned texture=(unsigned(cosmos::kMoonTexture[s.v*64+col])*(256-f)+unsigned(cosmos::kMoonTexture[s.v*64+((col+1)&63)])*f)>>8;
  const unsigned at=(s.y+6)*13+s.x+6;
  tile[at]=cosmos::lit(moon.tint,(140+texture*115/255)*s.shade/255);alpha[at]=s.coverage;
 }
 const unsigned fx=pose.fractionX,fy=pose.fractionY;
 const unsigned weights[]={(256-fx)*(256-fy),fx*(256-fy),(256-fx)*fy,fx*fy};
 constexpr unsigned denominator=255u*65536u;
 for(int row=1;row<13;++row)for(int col=1;col<13;++col){
  const int x=pose.x+col-6,y=pose.y+row-6;if(x<0||x>=216||y<0||y>=216)continue;
  const unsigned at=row*13+col,samples[]={at,at-1,at-13,at-14};unsigned a=0,r=0,g=0,b=0;
  for(unsigned i=0;i<4;++i){const unsigned coverage=unsigned(alpha[samples[i]])*weights[i];const uint16_t color=tile[samples[i]];a+=coverage;r+=(color>>11)*coverage;g+=((color>>5)&63)*coverage;b+=(color&31)*coverage;}
  if(!a)continue;
  const uint16_t behind=pixels[y*216+x];const unsigned inverse=denominator-a;
  r=(r+(behind>>11)*inverse+denominator/2)/denominator;
  g=(g+((behind>>5)&63)*inverse+denominator/2)/denominator;
  b=(b+(behind&31)*inverse+denominator/2)/denominator;
  pixels[y*216+x]=uint16_t((r<<11)|(g<<5)|b);
 }
}
// All six share the original framebuffer and one geometry table in Flash.
// Display periods are artistic, not real astronomical rotation times.
inline void render(uint16_t* pixels,uint32_t time,unsigned index,unsigned layers=15){
 std::memset(pixels,0,216*216*sizeof(uint16_t));
 if(index>=6)return;
 const uint16_t phase=uint16_t(uint64_t(time%kLoopMs)*65536/kLoopMs);
 static constexpr int turns[]={1,-1,1,2,-1,2};
 const uint16_t spin=uint16_t(int(phase)*turns[index]);
 cosmos::MoonPose moons[5];
 const unsigned count=moonCount(index);
 if(layers&8)for(unsigned m=0;m<count;++m){moons[m]=moonPose(time,index,m);if(!moons[m].front)drawMoon(pixels,moons[m],kSatellites[kMoonOffsets[index]+m]);}
 if(hasRings(index)&&(layers&4))rings(pixels,phase,false,index);
 if(layers&1){
  const uint16_t* map=texture(index);
  int16_t rowFlow[128]={};
  if(index==1||index==3||index==5)for(unsigned row=0;row<128;++row){
   const uint16_t v=uint16_t(row*65535u/127);
   const int latitude=cosmos::sine(uint16_t(v*3));
   const int wave=cosmos::sine(uint16_t(phase*3+v*2))*latitude/32767;
   rowFlow[row]=int16_t(wave*(index==3?420:250)/32767);
  }
  for(const auto &s:kGlobe){
   // Reuse row poses instead of calculating cloud trigonometry for every pixel.
   const int flow=rowFlow[s.v>>9];
   const uint16_t color=sample(map,uint16_t(s.u+spin+flow),s.v);
   cosmos::put(pixels,s.offset,cosmos::lit(color,s.shade),s.coverage);
  }
 }
 if((layers&2)&&index!=0){
  static constexpr uint16_t colors[]={0,0xfed5,0xd28c,0xeefb,0x5f7f,0x229f};
  for(const auto &s:kHalo)cosmos::put(pixels,s.offset,colors[index],s.alpha*(index==2?1:2)/2);
 }
 if(hasRings(index)&&(layers&4))rings(pixels,phase,true,index);
 if(layers&8)for(unsigned m=0;m<count;++m)if(moons[m].front)drawMoon(pixels,moons[m],kSatellites[kMoonOffsets[index]+m]);
}
class Scene {
 public:
 uint32_t timeMs=0;
 void update(uint32_t elapsed){timeMs=(timeMs+elapsed%kLoopMs)%kLoopMs;}
 template<class Canvas>void render(Canvas &canvas,unsigned index)const{planets::render(canvas.getBuffer(),timeMs,index);}
};
} // namespace planets
