#pragma once
#include "ReefArt.h"

namespace jellychase {
constexpr float kWindow=.93f;
inline P screen(P p) { return {108+(p.x-120)*kWindow,108+(p.y-120)*kWindow}; }

struct RoundedArm {
  P upper, lower, upperTip, lowerTip, cap;
};

inline RoundedArm roundedArm(P tip, float side) {
  const float dx=tip.x*side-14,dy=tip.y+8;
  const float inverseLength=1/std::sqrt(dx*dx+dy*dy);
  const P normal{dy*side*inverseLength,-dx*inverseLength};
  const P center{14*side+dx*side*.57f,-8+dy*.57f};
  const auto spread=[normal](P p,float width) {
    return P{p.x+normal.x*width,p.y+normal.y*width};
  };
  return {spread(center,5.6f),spread(center,-5.6f),spread(tip,2.2f),spread(tip,-2.2f),
    {tip.x+dx*side*inverseLength*1.5f,tip.y+dy*inverseLength*1.5f}};
}

inline void sampleCubic(P *points,unsigned count,P a,P b,P c,P d){
  for(unsigned j=0;j<count;++j){const float u=float(j)/count,v=1-u;points[j]={
    v*v*v*a.x+3*v*v*u*b.x+3*v*u*u*c.x+u*u*u*d.x,
    v*v*v*a.y+3*v*v*u*b.y+3*v*u*u*c.y+u*u*u*d.y};}
}

template<unsigned N>void sampleSoftOutline(const P (&knots)[N],P (&points)[N*3]){
  for(unsigned i=0;i<N;++i){
    const P a=knots[i],d=knots[(i+1)%N],before=knots[(i+N-1)%N],after=knots[(i+2)%N];
    const P b{a.x+(d.x-before.x)*.12f,a.y+(d.y-before.y)*.12f};
    const P c{d.x-(after.x-a.x)*.12f,d.y-(after.y-a.y)*.12f};
    sampleCubic(points+i*3,3,a,b,c,d);
  }
}

class Drawing {
  Pen &pen;
  Pose pose;
  bool transformed;
  float co,si;
 public:
  explicit Drawing(Pen &p):pen(p),pose{},transformed(false),co(1),si(0){}
  Drawing(Pen &p,const Pose &a):pen(p),pose(a),transformed(true),co(cs(a.angle)),si(sn(a.angle)){}
  P at(P p)const {
    if(transformed){const float x=p.x*pose.sx*pose.dir,y=p.y*pose.sy;p={pose.x+x*co-y*si,pose.y+x*si+y*co};}
    return screen(p);
  }
  void ink(Color c,float w,float power=1){pen.weight(w*kWindow);pen.color(c,power);}
  void line(P a,P b){pen.line(at(a),at(b));}
  void curve(P a,P b,P c,P d,unsigned steps=9){pen.curve(at(a),at(b),at(c),at(d),steps);}
  void oval(P center,float rx,float ry,int fill=-1,unsigned steps=16){
    P points[28]; steps=std::min(steps,28u);
    for(unsigned i=0;i<steps;++i){const float a=tau*i/steps;points[i]=at({center.x+rx*cs(a),center.y+ry*sn(a)});}
    if(fill>=0)pen.mask(points,steps,uint16_t(fill));
    pen.path(points,steps,true);
  }
  template<unsigned N>void outline(const P (&points)[N],bool mask=false){
    P projected[N];for(unsigned i=0;i<N;++i)projected[i]=at(points[i]);
    if(mask)pen.mask(projected,N);
    pen.path(projected,N,true);
  }
  template<unsigned N>void maskedOutline(P (&points)[N]){
    for(P &point:points)point=at(point);
    pen.mask(points,N);pen.path(points,N,true);
  }
  template<unsigned N>void softOutline(const P (&knots)[N]){
    P projected[N*3];
    sampleSoftOutline(knots,projected);
    maskedOutline(projected);
  }
};

inline void drawSponge(Pen &pen,const Frame &f){
  const Pose &p=f.sponge;Drawing d(pen,p);
  for(const int side:{-1,1}){
    const float step=p.stride*side,hip=side*9.f;
    const P knee{hip+4*step,24-std::max(0.f,step)*3};
    const P foot{hip+6*step+2,30-std::max(0.f,step)*6+1.5f*p.knee*side-p.cheer*2};
    d.ink(gold,2.15f);d.line({hip,16},knee);
    d.ink(white,2.3f);d.line(knee,foot);
    d.ink({150,180,227},1.15f);d.oval({foot.x+2,foot.y+2},7,2.6f,0);
  }
  const P away{-25-3*p.stride-2*p.cheer,mix(5+7*p.stride,-27,p.cheer)};
  d.ink(gold,1.55f,.84f);d.curve({-20,0},{-25,4},{away.x-1,away.y+5},away);
  d.oval(away,2.45f,2.5f,0);
  const P body[]={{-21,-33},{-14,-34},{-6,-33},{0,-35},{8,-33},{15,-34},{21,-33},{23,-26},
    {22,-19},{24,-12},{22,-5},{23,3},{18,8},{-18,8},{-23,3},{-22,-5},{-24,-12},{-21,-19},{-24,-27}};
  d.ink(gold,1.6f);d.softOutline(body);
  d.ink({212,162,71},.8f,.68f);
  d.oval({-15,-27},2.75f,2.05f);d.oval({15,-29},2.15f,1.6f);d.oval({-17,1},1.9f,1.3f);d.oval({16,4},1.66f,1.06f);
  const P clothes[]={{-20,7},{21,7},{21,19},{14,21},{0,20},{-13,21},{-20,19}};
  d.ink(brown,1.28f);d.outline(clothes,true);
  d.ink(white,1);d.line({-20,8},{21,8});d.line({-20,13},{20,13});
  d.line({-16,9},{-7,13});d.line({-7,13},{-3,9});d.line({15,9},{8,13});d.line({8,13},{4,9});
  const P tie[]={{-3,10},{3,10},{2,14},{4,17},{0,20},{-4,17},{-2,14}};
  d.ink(red,1.1f);d.outline(tie,true);
  const P hand=f.net.hand;
  d.ink(gold,1.55f);d.curve({20,1},{25,3},{hand.x-2,hand.y+6},hand);d.oval(hand,2.4f,2.25f,0);
  const float eyeOpen=1-.87f*p.blink;
  const float glance=std::max(-.9f,std::min(1.15f,(f.jelly.x-p.x)*p.dir/30));
  for(float x:{-7.3f,7.3f}){
    x+=(1-p.front)*1.2f;
    const float y=-18.6f-.4f*p.happy;
    d.ink({253,240,182},.9f);
    for(int l=-1;l<=1;++l)d.line({x+l*3.5f,y-6.2f*eyeOpen},{x+l*5.f,y-10.2f*eyeOpen});
    d.ink(white,.73f);d.oval({x,y},6.7f,7.2f*eyeOpen,rgb({236,235,243}));
    if(eyeOpen>.25f){
      d.ink({73,188,242},.65f);d.oval({x+glance,y+.7f},3.05f,3.65f*eyeOpen,rgb({63,155,217}));
      d.ink({20,27,42},.58f);d.oval({x+glance+.15f,y+.7f},1.6f,2.2f*eyeOpen,0,12);
      d.ink(white,.83f);d.line({x+glance-.65f,y-1},{x+glance-.65f,y-.3f});
    }
  }
  const float nose=2.3f+(1-p.front)*3.1f,smile=-4.5f-1.1f*p.happy,depth=2+3.5f*p.happy;
  d.ink(gold,1.10f);d.curve({nose-3.4f,-9.8f},{nose+6,-14},{nose+7,-5.3f},{nose+.7f,-7.5f});
  d.ink({255,172,107},1.05f);d.curve({-12,smile},{-8,depth+1},{8,depth+1},{12,smile});
  d.curve({-12,smile},{-5,smile+3.2f},{5,smile+3.2f},{12,smile});
  d.ink(white,1);for(float x:{-2.3f,2.3f})d.line({x,smile+1.9f},{x,smile+4.3f});
  if(p.happy>.28f){d.ink(pink,.8f);d.curve({-3,depth-1},{0,depth-3},{2,depth-3},{4,depth-1},5);}
}

inline void sampleArm(P *points,const P (&endpoints)[4],const P (&controls)[3]){
  for(unsigned q=0;q<3;++q)for(unsigned j=0;j<4;++j){
    const float u=j*.25f,v=1-u;
    const P a=endpoints[q],b=controls[q],c=endpoints[q+1];
    points[q*4+j]={v*v*a.x+2*v*u*b.x+u*u*c.x,v*v*a.y+2*v*u*b.y+u*u*c.y};
  }
}

constexpr unsigned kPatrickOutlineSize=26*3;
inline void patrickOutline(const Pose &p,P (&points)[kPatrickOutlineSize]){
  const float lead=p.stride,liftL=std::max(0.f,lead)*6,liftR=std::max(0.f,-lead)*6;
  const float tuck=4*(1-ramp(p.x,25,37));
  const auto armHeight=[](float y) {
    const float swing=std::max(0.f,y+5);
    return y-swing+swing/(1+.42f*swing);
  };
  const P l{mix(-26-lead*1.6f,-24.5f,p.cheer)+tuck,armHeight(mix(-2-lead*9,-26.5f,p.cheer))};
  const P r{mix(27+lead*1.6f,24.5f,p.cheer)-tuck,armHeight(mix(-1+lead*10,-28,p.cheer))};
  auto left=roundedArm(l,-1),right=roundedArm(r,1);
  // Keep the lower edge outside the waist as it leaves the arm root.
  left.lower.y=std::min(-3.f,left.lower.y);
  right.lower.y=std::min(-3.f,right.lower.y);
  const P body[]={{-18,14},{-22,4},{-18,-3},left.lower,l,left.upper,{-12,-13},
    {-7,-24},{-1,-36},{3,-37},{8,-27},{13,-13},right.upper,r,right.lower,{18,-3},
    {22,4},{18,14},{17-lead*3,22-liftR},{12-lead*4,28-liftR},{8-lead*3,27-liftR},{4,21},{-3,21},
    {-8+lead*3,27-liftL},{-12+lead*4,28-liftL},{-17+lead*3,22-liftL}};
  sampleSoftOutline(body,points);
  sampleCubic(points,6,body[0],{-23,9},{-22,2},body[2]);
  sampleArm(points+6,{body[2],left.lowerTip,left.upperTip,body[6]},
    {left.lower,left.cap,left.upper});
  sampleArm(points+33,{body[11],right.upperTip,right.lowerTip,body[15]},
    {right.upper,right.cap,right.lower});
  sampleCubic(points+45,6,body[15],{22,2},{23,9},body[17]);
}

inline void drawPatrick(Pen &pen,const Frame &f){
  const auto &p=f.patrick;Drawing d(pen,p);
  const float lead=p.stride,liftL=std::max(0.f,lead)*6,liftR=std::max(0.f,-lead)*6;
  P body[kPatrickOutlineSize];
  patrickOutline(p,body);
  d.ink(pink,1.55f);d.maskedOutline(body);
  const P shorts[]={{-18,12},{0,14},{18,11},{16-lead*3,21-liftR*.38f},{9,22},{3,21},{-4,21},{-14,22-liftL*.35f}};
  d.ink(lime,1.16f);d.softOutline(shorts);
  d.ink(purple,.9f);
  for(const P center:{P{-11,18-liftL*.25f},P{10,17.5f-liftR*.25f}}){
    P flower[15];for(int i=0;i<15;++i){const float a=i*tau/15,radius=2.65f*(.70f+.29f*cs(a*5));flower[i]={center.x+radius*cs(a),center.y+radius*sn(a)};}
    d.outline(flower);
  }
  d.ink({196,102,144},.85f);d.curve({-2,6},{-5,6},{-3,10},{0,8},6);
  const float eyeOpen=1-.87f*p.blink,face=mix(1.45f,.2f,p.front);
  const float gaze=std::max(-.84f,std::min(1.18f,(f.jelly.x-p.x)*p.dir/32));
  for(float x:{face-4.3f,face+4.3f}){
    d.ink(white,.70f);d.oval({x,-18.6f},3.85f,6.65f*eyeOpen,rgb({245,242,247}));
    if(eyeOpen>.25f){d.ink({22,20,35},.55f);d.oval({x+.4f+gaze,-17.1f},1.36f,2.32f*eyeOpen,0,11);}
    d.ink({245,156,184},.86f);d.curve({x-2.4f,-26.5f},{x-1,-29},{x+1,-29},{x+2.5f,-26.7f},5);
  }
  const float top=-7.4f-.5f*p.happy,base=-.9f+5*p.happy;
  d.ink({255,169,204},1.1f);d.curve({-9,top},{-6,base+2},{6,base+2},{10,top-1});
  d.curve({-9,top},{-3,top+3},{4,top+3},{10,top-1});
  if(p.happy>.24f){d.ink(pink,.76f);d.curve({-3,base},{0,base-3},{3,base-3},{6,base-.5f},5);}
}

inline void drawJelly(Pen &pen,P center,float t,unsigned index,bool caught){
  const float phase=t*tau*(index?1.25f:1.5f)+index*1.3f,pulse=sn(phase),size=index?.79f:.91f;
  const Pose p{center.x,center.y+(caught?0:1.8f*sn(phase+.85f)),
    (caught?.042f:.115f)*sn(phase-.6f),size*(1+(caught?.055f:.16f)*pulse),size*(1-(caught?.08f:.17f)*pulse)};
  Drawing d(pen,p);
  for(int i=0;i<4;++i){
    const float x=-6.5f+i*4.3f,s=sn(phase-1.4f+i)*(caught?1.15f:2.8f);
    d.ink(i%2?pink:purple,.94f,.82f);d.curve({x,1},{x+3,5},{x+s-2,9},{x+s+1,12.f+i%2},9);
  }
  d.ink({255,158,215},1.22f);
  d.curve({-10,0},{-11,-16},{11,-16},{10,0},16);
  for(int i=0;i<4;++i){float x=-10+5*i;d.curve({x,0},{x+1,3.3f},{x+4,3.3f},{x+5,0},5);}
  d.ink({255,216,240},.72f,.79f);d.curve({-6,-6},{-4,-10},{-1,-11},{3,-10},8);
  d.ink(pink,1);d.line({-3,-3},{-3,-2.4f});d.line({3,-3},{3,-2.4f});
  d.curve({-1.2f,-.5f},{-.6f,.5f},{.6f,.5f},{1.2f,-.5f},5);
}

inline void drawNet(Pen &pen,const Net &net,bool foreground){
  Drawing d(pen);
  const float c=cs(net.tilt),s=sn(net.tilt);
  auto at=[&](float x,float y){return P{net.rim.x+x*c-y*s,net.rim.y+x*s+y*c};};
  if(!foreground){
    d.ink(brown,1.4f);d.line(net.grip,at(0,1.5f));
    d.ink(cyan,1,.52f);d.curve(at(-12,-1),at(-10,13),at(4,24),at(12,-1),15);
    return;
  }
  d.ink(cyan,.66f,.54f);
  for(float x:{-8.f,-4.f,0.f,4.f,8.f})d.curve(at(x,-1),at(x*.93f,5),at(x*.75f,8),at(x*.40f,13.5f-std::fabs(x)*.45f),6);
  for(int y:{3,7,11}){const float x=11-y*.54f;d.curve(at(-x,y),at(-3,y+2.4f),at(3,y+2.4f),at(x,y),8);}
  d.ink(cyan,1.34f);d.curve(at(-12,-1),at(-12,-8.6f),at(12,-8.6f),at(12,-1));
  d.curve(at(12,-1),at(12,6.6f),at(-12,6.6f),at(-12,-1));
}

inline void drawRay(Pen &pen,float p){
  Drawing d(pen);const float route=p-.5f,yaw=std::atan2(.92f*sn(route),cs(route)),pitch=.07f*sn(p*2);
  const float roll=.25f+.18f*sn(p),cy=cs(yaw),sy=sn(yaw),cp=cs(pitch),sp=sn(pitch),cr=cs(roll),sr=sn(roll);
  const reef::Vec3 forward{cy*cp,sp,sy*cp},right{sy*cr-sp*cy*sr,cp*sr,-cy*cr-sp*sy*sr},
    normal{-sy*sr-sp*cy*cr,cp*cr,cy*sr-sp*sy*cr};
  auto at=[&](reef::Vec3 v,bool flex=true){
    if(flex){const float u=unit(std::fabs(v.y)/42),flap=std::sqrt(u)*u*18*sn(p*5-u*1.65f-(20-v.x)/42*.9f);v.z+=flap;v.y*=1-flap*flap*.0004f;}
    const float z=forward.z*v.x+right.z*v.y+normal.z*v.z+2,zoom=235/std::max(65.f,235+z)*.87f;
    return P{119+53*sn(route)+(forward.x*v.x+right.x*v.y+normal.x*v.z)*zoom,
      51+10*sn(p*2+.7f)+(forward.y*v.x+right.y*v.y+normal.y*v.z)*zoom};
  };
  for(const auto &stroke:reef::rayArt){
    d.ink(stroke.color==32767?Color{139,233,244}:Color{67,177,207},stroke.glow?1.9f:1.1f,.69f*stroke.alpha/255);
    P last=at(stroke.points[0]);for(unsigned i=1;i<stroke.count;++i){const P next=at(stroke.points[i]);d.line(last,next);last=next;}
  }
  P last=at({-24,0,0});d.ink(cyan,1.2f,.55f);
  for(int i=1;i<=9;++i){const float u=i/9.f,s=sn(p*5.75f-u*4.2f);const P next=at({-24-i*4.5f,u*s*5,u*s*3},false);d.line(last,next);last=next;}
  d.ink(white,1.15f,.85f);for(auto v:reef::rayEyes){const P e=at(v);d.line(e,{e.x+.2f,e.y});}
}

inline void drawEnvironment(Pen &pen,float p){
  Drawing d(pen);drawRay(pen,p);
  constexpr Color bubbleColors[]={cyan,purple,pink,gold};
  constexpr float bubbles[][3]={{21,3.2f,.22f},{47,2.3f,.78f},{74,3.8f,.49f},{102,1.8f,.90f},{133,2.7f,.12f},
    {157,3.3f,.68f},{184,2.1f,.34f},{214,4.4f,.52f},{226,2.3f,.94f}};
  for(int i=0;i<9;++i){
    const auto &b=bubbles[i];float u=p/tau+b[2];if(u>=1)u-=1;
    const float x=b[0]+5*sn(tau*u+i),y=224-213*u,fade=.72f*std::max(0.f,sn(tau*.5f*u));
    for(int arc=0;arc<4;++arc){
      d.ink(bubbleColors[(arc+i)%4],.84f,fade);
      for(int j=0;j<4;++j){const float a=(arc*4+j)*tau/16,q=a+tau/16;d.line({x+b[1]*cs(a),y+b[1]*sn(a)},{x+b[1]*cs(q),y+b[1]*sn(q)});}
    }
  }
  constexpr float leaves[][3]={{14,37,-13},{18,49,6},{24,33,12},{29,25,13},{198,22,-9},{210,33,-15},{219,49,-9},{224,43,5},{229,26,8}};
  for(int i=0;i<9;++i){const float x=leaves[i][0],y=229+i%3,h=leaves[i][1],dx=leaves[i][2]+4*sn(p*3+i*.68f);
    d.ink(lime,.92f,.53f);d.curve({x-1.7f,y},{x-3,y-.31f*h},{x+.76f*dx-3,y-.67f*h},{x+dx,y-h});
    d.ink({89,173,83},.85f,.49f);d.curve({x+1.7f,y},{x+3,y-.28f*h},{x+.82f*dx+3,y-.63f*h},{x+dx,y-h});
  }
  constexpr float stones[][4]={{33,223,9,5},{48,227,4,3},{79,228,5,3},{120,224,8,4},{154,229,5,3},{194,225,10,5},{212,229,6,3}};
  constexpr Color rockColors[]={{145,120,181},{98,152,178},{178,120,135}};
  for(unsigned i=0;i<7;++i){const auto &r=stones[i];const float x=r[0],y=r[1],w=r[2],h=r[3];
    const P rock[]={{x-w,y},{x-.7f*w,y-.45f*h},{x-.28f*w,y-h},{x+.25f*w,y-.8f*h},{x+w,y-.35f},{x+.44f*w,y+.7f}};
    d.ink(rockColors[i%3],.67f,.50f);d.outline(rock);d.line({x-.7f*w,y-.45f*h},{x+.25f*w,y-.4f*h});
  }
}

inline void drawCelebration(Pen &pen,const Frame &f){
  Drawing d(pen);
  const float burst=ramp(f.t,15.03f,15.22f)*(1-ramp(f.t,15.34f,16.11f));
  auto star=[&](P center,float size,float power,Color color){
    d.ink(color,.88f,power);d.line({center.x-size,center.y},{center.x+size,center.y});
    d.line({center.x,center.y-size},{center.x,center.y+size});
  };
  if(burst>.02f)for(int i=0;i<6;++i){const float a=tau*i/6+.18f,r=14+15*ramp(f.t,15.16f,16.11f);
    star({f.net.rim.x+r*cs(a),f.net.rim.y+r*sn(a)},i%2?1.8f:3.3f,burst,i%2?pink:gold);}
  if(f.sponge.cheer>.04f)for(int i=0;i<4;++i){const auto &a=i<2?f.patrick:f.sponge;const float pulse=.5f+.5f*sn(tau*(f.t*1.3f+i*.24f));
    star({a.x+(i%2?20:-20),a.y-34-pulse*6},1.65f+pulse*.75f,a.cheer*(.4f+pulse*.55f),i%2?cyan:gold);}
}

inline void render(uint16_t *pixels,uint32_t time,uint32_t cycle=0,unsigned layers=15){
  std::fill_n(pixels,216*216,uint16_t(0));
  const auto f=motion(time,cycle);Pen pen(pixels);
  if(layers&1)drawEnvironment(pen,f.t*tau/24);
  if(layers&2){drawJelly(pen,f.other,f.t,1,false);if(!f.caught)drawJelly(pen,f.jelly,f.t,0,false);}
  if(layers&4)drawNet(pen,f.net,false);
  if((layers&2)&&f.caught)drawJelly(pen,f.jelly,f.t,0,true);
  if(layers&4)drawNet(pen,f.net,true);
  if(layers&8){
    if(f.t>9.1f&&f.t<15.05f){drawSponge(pen,f);drawPatrick(pen,f);}
    else {drawPatrick(pen,f);drawSponge(pen,f);}
    drawCelebration(pen,f);
  }
}
class Scene {
 public:
  uint32_t timeMs=0,cycle=0;
  void update(uint32_t elapsed){const uint32_t total=timeMs+elapsed%kLoopMs;cycle+=elapsed/kLoopMs+total/kLoopMs;timeMs=total%kLoopMs;}
  template<class Canvas>void render(Canvas &canvas) const {jellychase::render(canvas.getBuffer(),timeMs,cycle);}
};
} // namespace jellychase
