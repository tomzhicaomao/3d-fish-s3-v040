#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "FastReefMath.h"

// Procedural neon character animation. No frame tables, heap work or extra canvas.
namespace jellychase {
constexpr uint32_t kLoopMs=22000;
constexpr float tau=6.28318530718f;
struct P {float x,y;};
struct Color {uint8_t r,g,b;};
constexpr Color gold{255,219,76},pink{255,133,191},white{225,248,255},cyan{97,229,255},purple{188,138,255},red{255,105,105},lime{179,243,111},brown{210,148,92};
inline float sn(float a){return reef::fastSin(a);}
inline float cs(float a){return reef::fastCos(a);}
inline P lerp(P a,P b,float u){return {a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u};}
inline uint16_t rgb(Color c,float gain=1){return uint16_t((unsigned(std::min(255.f,c.r*gain))>>3)<<11|(unsigned(std::min(255.f,c.g*gain))>>2)<<5|(unsigned(std::min(255.f,c.b*gain))>>3));}
class Pen {
 uint16_t *pixels;uint16_t ink[160]{},coverage[160]{};float weight_=-1;uint32_t inkKey=0;bool inkReady=false;
 void put(int x,int y,uint16_t ink){if(x<0||x>=216||y<0||y>=216||!ink)return;auto &old=pixels[y*216+x];old=uint16_t((std::max(old>>11,ink>>11)<<11)|(std::max((old>>5)&63,(ink>>5)&63)<<5)|std::max(old&31,ink&31));}
 public:
 explicit Pen(uint16_t *p):pixels(p){weight(1);color(white);}
 void weight(float width){
  if(std::fabs(width-weight_)<.0001f)return;
  weight_=width;inkReady=false;
  // Smooth core and halo overlap, rather than switching abruptly at the edge.
  for(int i=0;i<160;++i){const float d=std::sqrt(i/16.f),core=std::max(0.f,std::min(1.f,(width+1)*.5f-d)),h=std::max(0.f,1-d/3.2f),glow=.22f*h*h;coverage[i]=uint16_t(std::lround(std::max(core,glow)*255))|(core>=glow?256:0);}
 }
 void color(Color c,float power=1){
  Color core{uint8_t(c.r+(255-c.r)*.22f),uint8_t(c.g+(255-c.g)*.22f),uint8_t(c.b+(255-c.b)*.22f)};
  const uint32_t key=(uint32_t(c.r)<<24)|(uint32_t(c.g)<<16)|(uint32_t(c.b)<<8)|uint32_t(std::lround(power*255));
  if(inkReady&&inkKey==key)return;
  const unsigned powerByte=unsigned(std::lround(power*255));
  for(int i=0;i<160;++i){const Color v=coverage[i]&256?core:c;const unsigned a=(coverage[i]&255)*powerByte/255;ink[i]=uint16_t(((v.r*a/255)>>3)<<11|((v.g*a/255)>>2)<<5|((v.b*a/255)>>3));}
  inkKey=key;inkReady=true;
 }
 void line(P a,P b){
  bool steep=std::fabs(b.y-a.y)>std::fabs(b.x-a.x);if(steep){std::swap(a.x,a.y);std::swap(b.x,b.y);}if(a.x>b.x)std::swap(a,b);
  const float dx=b.x-a.x,dy=b.y-a.y,slope=dx>.0001f?dy/dx:0,normal=16/(1+slope*slope);
  // Scan only the major-axis span. Perpendicular coverage keeps diagonal widths even.
  const int start=int(std::floor(a.x+.5f)),end=int(std::floor(b.x+.5f));
  for(int x=start;x<=end;++x){const float center=a.y+(x-a.x)*slope;const int row=int(std::floor(center));
   for(int off=-4;off<=5;++off){const int y=row+off;const float d=y-center;const unsigned index=unsigned(d*d*normal+.5f);if(index>=160)continue;if(steep)put(y,x,ink[index]);else put(x,y,ink[index]);}
  }
 }
 void cap(P p){const int x0=int(std::floor(p.x)),y0=int(std::floor(p.y));for(int y=y0-3;y<=y0+4;++y)for(int x=x0-3;x<=x0+4;++x){float dx=x-p.x,dy=y-p.y;unsigned index=unsigned((dx*dx+dy*dy)*16+.5f);if(index<160)put(x,y,ink[index]);}}
 void path(const P *p,unsigned n,bool close=false){for(unsigned i=1;i<n;++i)line(p[i-1],p[i]);if(close&&n>2)line(p[n-1],p[0]);}
 void ellipse(P center,float rx,float ry,float angle=0,unsigned segments=28){const float co=cs(angle),si=sn(angle);P first{},previous{};for(unsigned i=0;i<=segments;++i){float a=tau*i/segments,x=rx*cs(a),y=ry*sn(a);P p{center.x+x*co-y*si,center.y+x*si+y*co};if(i)line(previous,p);else first=p;previous=p;}line(previous,first);}
 void curve(P a,P b,P c,P d,unsigned steps=14){P old=a;for(unsigned i=1;i<=steps;++i){float u=float(i)/steps,v=1-u;P p{v*v*v*a.x+3*v*v*u*b.x+3*v*u*u*c.x+u*u*u*d.x,v*v*v*a.y+3*v*v*u*b.y+3*v*u*u*c.y+u*u*u*d.y};line(old,p);old=p;}cap(a);cap(d);}
 void mask(const P *p,unsigned n,uint16_t fill=0){
  float lo=216,hi=0;for(unsigned i=0;i<n;++i){lo=std::min(lo,p[i].y);hi=std::max(hi,p[i].y);}float cuts[40];
  for(int y=std::max(0,int(std::ceil(lo)));y<=std::min(215,int(std::floor(hi)));++y){unsigned count=0;for(unsigned i=0,j=n-1;i<n;j=i++){if((p[i].y>y)!=(p[j].y>y)&&count<40)cuts[count++]=p[j].x+(y-p[j].y)*(p[i].x-p[j].x)/(p[i].y-p[j].y);}std::sort(cuts,cuts+count);for(unsigned k=0;k+1<count;k+=2)for(int x=std::max(0,int(std::ceil(cuts[k])));x<=std::min(215,int(std::floor(cuts[k+1])));++x)pixels[y*216+x]=fill;}
 }
};
} // namespace jellychase

#include "JellyfishChaseMotion.h"
#include "JellyfishChaseArt.h"
