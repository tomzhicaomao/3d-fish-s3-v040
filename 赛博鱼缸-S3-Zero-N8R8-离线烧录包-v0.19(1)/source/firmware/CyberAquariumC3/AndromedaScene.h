#pragma once
#include "CosmosScene.h"
#include "AndromedaArt.h"
namespace andromeda {
struct Transform {int32_t stepX,stepY,originX,originY,cx,cy,scale,c,s;uint16_t phase;};
inline Transform transform(uint32_t time){
 const uint16_t phase=uint16_t(uint64_t(time%kLoopMs)*65536/kLoopMs);
 const int wave=cosmos::sine(phase),zoom=74711+int(int64_t(4260)*wave/32767);
 const uint16_t angle=uint16_t(int64_t(365)*wave/32767);
 const int c=cosmos::sine(uint16_t(angle+16384)),s=cosmos::sine(angle);
 const int32_t scale=int(int64_t(216)*zoom/kHeight);
 const int32_t stepX=int((int64_t(c)*65536*65536)/(int64_t(32767)*scale));
 const int32_t stepY=int((-int64_t(s)*65536*65536)/(int64_t(32767)*scale));
 const int32_t cx=108*65536+int(int64_t(171000)*wave/32767);
 const int32_t cy=108*65536+int(int64_t(190000)*cosmos::sine(uint16_t(phase*2))/32767);
 return {stepX,stepY,kWidth*32768-int((int64_t(stepX)*cx-int64_t(stepY)*cy)>>16),
         kHeight*32768-int((int64_t(stepY)*cx+int64_t(stepX)*cy)>>16),cx,cy,scale,c,s,phase};
}
inline uint16_t sample(int32_t u,int32_t v){
 const int x=u>>16,y=v>>16;if(x<0||y<0||x>=kWidth-1||y>=kHeight-1)return 0;
 const unsigned fx=(u>>8)&255,fy=(v>>8)&255;
 uint16_t color=cosmos::mix(cosmos::mix(kPhoto[y*kWidth+x],kPhoto[y*kWidth+x+1],fx),
                            cosmos::mix(kPhoto[(y+1)*kWidth+x],kPhoto[(y+1)*kWidth+x+1],fx),fy);
 // A narrow feather avoids a visible rectangular photo border on the square LCD.
 int edge=x;if(y<edge)edge=y;if(kWidth-2-x<edge)edge=kWidth-2-x;if(kHeight-2-y<edge)edge=kHeight-2-y;
 if(edge<5)color=cosmos::lit(color,unsigned(edge)*255/5);
 return color;
}
inline uint16_t screen(uint16_t behind,uint16_t color,unsigned alpha){
 const unsigned br=behind>>11,bg=(behind>>5)&63,bb=behind&31;
 const unsigned r=br+(31-br)*(color>>11)*alpha/(31*255),g=bg+(63-bg)*((color>>5)&63)*alpha/(63*255),b=bb+(31-bb)*(color&31)*alpha/(31*255);
 return uint16_t((r<<11)|(g<<5)|b);
}
inline void drawStars(uint16_t *pixels,const Transform &t){
 for(unsigned i=0;i<sizeof(kStars)/sizeof(kStars[0]);++i){
  const auto &star=kStars[i];const int32_t dx=star.x-kWidth*128,dy=star.y-kHeight*128;
  const int32_t xq=int((int64_t(t.c)*dx-int64_t(t.s)*dy)*t.scale/(32767ll*65536))+t.cx/256;
  const int32_t yq=int((int64_t(t.s)*dx+int64_t(t.c)*dy)*t.scale/(32767ll*65536))+t.cy/256;
  const int x=xq>>8,y=yq>>8;const unsigned fx=xq&255,fy=yq&255;
  unsigned amount=unsigned(cosmos::sine(uint16_t(t.phase*(2+i%3)+i*25022))+32767)*255/65534;
  amount=amount*amount/255;amount=amount*amount/255;amount=amount*166/255;
  for(int row=1;row<9;++row)for(int col=1;col<9;++col){
   const int xx=x+col-4,yy=y+row-4;if(xx<0||xx>=216||yy<0||yy>=216)continue;
   const int at=row*9+col;
   unsigned a=(unsigned(kGlow[at])*(256-fx)*(256-fy)+unsigned(kGlow[at-1])*fx*(256-fy)+unsigned(kGlow[at-9])*(256-fx)*fy+unsigned(kGlow[at-10])*fx*fy)>>16;
   pixels[yy*216+xx]=screen(pixels[yy*216+xx],star.color,a*amount/255);
  }
 }
}
inline void render(uint16_t *pixels,uint32_t time,bool stars=true){
 const auto t=transform(time);
 for(int y=0;y<216;++y){
  int32_t u=t.originX-y*t.stepY,v=t.originY+y*t.stepX;
  for(int x=0;x<216;++x,u+=t.stepX,v+=t.stepY)pixels[y*216+x]=sample(u,v);
 }
 if(stars)drawStars(pixels,t);
}
class Scene {
 public:uint32_t timeMs=0;
 void update(uint32_t elapsed){timeMs=(timeMs+elapsed%kLoopMs)%kLoopMs;}
 template<class Canvas>void render(Canvas &canvas)const{andromeda::render(canvas.getBuffer(),timeMs);}
};
} // namespace andromeda
