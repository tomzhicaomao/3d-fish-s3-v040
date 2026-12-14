#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Native C++ port of tools/aquarium-live-v9.js. No Arduino, heap or frame tables.
namespace reef {
constexpr float kPi=3.14159265358979323846f, kTau=2*kPi, kDt=1.0f/60;
inline float clamp(float x,float a,float b){return std::max(a,std::min(b,x));}
inline float smooth(float x){x=clamp(x,0,1);return x*x*(3-2*x);}
inline float approach(float a,float b,float d){return a+clamp(b-a,-d,d);}
inline float wrap(float a){return std::atan2(std::sin(a),std::cos(a));}
inline float wave(double a){return std::sin(static_cast<float>(std::remainder(a,static_cast<double>(kTau))));}
inline float cosine(double a){return std::cos(static_cast<float>(std::remainder(a,static_cast<double>(kTau))));}
struct Point {float x=0,y=0;};
inline Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y};}
inline Point operator-(Point a,Point b){return {a.x-b.x,a.y-b.y};}
inline Point operator*(Point a,float s){return {a.x*s,a.y*s};}
inline float length(Point a){return std::hypot(a.x,a.y);}
inline Point cubic(const Point *c,float u){const float v=1-u;return c[0]*(v*v*v)+c[1]*(3*v*v*u)+c[2]*(3*v*u*u)+c[3]*(u*u*u);}
inline Point derivative(const Point *c,float u){const float v=1-u;return (c[1]-c[0])*(3*v*v)+(c[2]-c[1])*(6*v*u)+(c[3]-c[2])*(3*u*u);}
struct Random {
 uint32_t state=1,calls=0;
 float value(){++calls;uint32_t t=(state+=0x6D2B79F5u);t=(t^(t>>15))*(t|1u);t^=t+((t^(t>>7))*(t|61u));return static_cast<double>(t^(t>>14))/4294967296.0;}
 float range(float a,float b){return a+(b-a)*value();}
};
inline float noise(uint32_t seed,int slot,int generation,int salt=0){
 uint32_t x=seed^(uint32_t(slot+1)*0x9e3779b1u)^(uint32_t(generation+1)*0x85ebca6bu)^uint32_t(salt);
 x=(x^(x>>16))*0x7feb352du;x=(x^(x>>15))*0x846ca68bu;return static_cast<double>(x^(x>>16))/4294967296.0;
}
struct Swimmer {
 float x=0,y=0,heading=0,yawRate=0,speed=0,cruise=0,rate=1,rateTarget=1;
 double clock=0,next=0,turnCooldown=0;
 Point path[4]{},pathDirection{1,0};float pathLengths[97]{},pathDistance=0,pathHeading=0;
 int pathSide=1,facing=1,direction=1,segments=0,turns=0;
 bool hasPath=false,turning=false;float turnElapsed=0;int turnFrom=1,turnTo=1;
 float pitch=.04f,pitchRate=0,roll=.74f;
};
struct Jelly {
 float x=178,y=76,vx=0,vy=0,goalX=66,goalY=148,cruise=1.8f;
 double next=80,bellClock=0,clocks[8]{};
 float bellRate=1,bellTarget=1,rates[8]{},targets[8]{},angle=0;
};
struct BubbleState {float x,y,speed,radius,phase,age;};
class World {
 public:
 uint32_t seed=1,steps=0;Random rng;double time=0,accumulator=0,grassClock=0,currentNext=0;
 float cx=0,cy=0,tx=.2f,ty=0,grassRate=1,grassTarget=1;
 Swimmer ray,fish[2];Jelly jelly;BubbleState legacyBubbles[9]{};
 void reset(uint32_t s){
  *this=World{};seed=s;rng.state=s;grassClock=rng.range(0,10);
  ray.x=90;ray.y=71;ray.heading=.22f;ray.speed=8;ray.next=12;ray.clock=rng.range(0,8);ray.cruise=9;ray.pathDirection={1,.12f};ray.pathHeading=.12f;
  for(int i=0;i<2;i++){auto &a=fish[i];a.x=i?106:70;a.y=i?184:141;a.direction=a.facing=a.pathSide=i?-1:1;a.heading=i?kPi:0;a.cruise=a.speed=i?13:16;a.next=rng.range(2,5);a.clock=rng.range(0,8);a.pathDirection={float(a.direction),0};}
  jelly.bellClock=rng.range(0,8);for(auto &c:jelly.clocks)c=rng.range(0,12);
  for(int i=0;i<8;i++){jelly.rates[i]=1;jelly.targets[i]=rng.range(.83f,1.17f);}
  for(auto &b:legacyBubbles)b=newBubble(true);
 }
 void advance(double seconds){if(!std::isfinite(seconds)||seconds<0)return;accumulator+=seconds;while(accumulator+1e-9>=1.0/60){step();accumulator-=1.0/60;}}
 private:
 BubbleState newBubble(bool initial=false){return {rng.range(10,230),initial?rng.range(8,233):rng.range(240,270),rng.range(3,7),rng.range(.65f,1.55f),rng.range(0,kTau),0};}
 void newPath(Swimmer &a,bool isRay){
  const int side=a.pathSide;const float mid=isRay?110:132;
  Point end{side>0?rng.range(isRay?164:183,isRay?177:198):rng.range(isRay?67:45,isRay?81:60),rng.range(isRay?77:91,isRay?145:164)};
  const float dy=end.y-a.y;Point outgoing{0,std::fabs(dy)>18?(dy>0?1.0f:-1.0f):(end.y>mid?-1.0f:1.0f)};
  float lead=rng.range(isRay?30:40,isRay?40:48),tail=rng.range(isRay?30:36,isRay?40:45);
  if(std::fabs(a.pathDirection.x)>.5f)lead=std::min(lead,std::fabs(end.x-a.x)*.33f);
  a.path[0]={a.x,a.y};a.path[1]=a.path[0]+a.pathDirection*lead;a.path[2]=end-outgoing*tail;a.path[3]=end;
  Point last=a.path[0];a.pathLengths[0]=0;
  for(int i=1;i<=96;i++){Point p=cubic(a.path,i/96.0f);a.pathLengths[i]=a.pathLengths[i-1]+length(p-last);last=p;}
  a.pathDistance=0;a.pathDirection=outgoing;a.pathSide=-side;++a.segments;a.hasPath=true;
 }
 void follow(Swimmer &a,bool isRay=false){
  if(!a.hasPath)newPath(a,isRay);
  a.pathDistance+=a.speed*kDt;
  if(a.pathDistance>=a.pathLengths[96]){float excess=a.pathDistance-a.pathLengths[96];a.x=a.path[3].x;a.y=a.path[3].y;newPath(a,isRay);a.pathDistance=excess;}
  int lo=0,hi=96;while(hi-lo>1){int m=(lo+hi)/2;if(a.pathLengths[m]>a.pathDistance)hi=m;else lo=m;}
  float u=(lo+clamp((a.pathDistance-a.pathLengths[lo])/std::max(1e-6f,a.pathLengths[hi]-a.pathLengths[lo]),0,1))/96;
  Point p=cubic(a.path,u),v=derivative(a.path,u);a.x=p.x;a.y=p.y;a.pathHeading=std::atan2(v.y,v.x);
 }
 void fishStep(int i){
  auto &a=fish[i];if(time>=a.next){a.cruise=rng.range(i?11:13,i?16:19);a.rateTarget=rng.range(.78f,1.22f);a.next=time+rng.range(4,10);}
  float brake=0;const Point others[]={{fish[1-i].x,fish[1-i].y},{ray.x,ray.y},{jelly.x,jelly.y}};
  for(Point o:others){Point d=o-Point{a.x,a.y};float dist=length(d);if(dist<33&&d.x*std::cos(a.heading)+d.y*std::sin(a.heading)>0)brake=std::max(brake,smooth((33-dist)/25));}
  a.speed=approach(a.speed,a.cruise*(1-.2f*brake),2.4f*kDt);float previous=a.heading;follow(a);a.heading+=wrap(a.pathHeading-a.heading);a.yawRate=wrap(a.heading-previous)/kDt;a.direction=std::cos(a.heading)>=0?1:-1;
  if(a.turning){a.turnElapsed+=kDt;if(a.turnElapsed>=.24f-1e-6f){a.facing=a.turnTo;a.turning=false;a.turnCooldown=time+.65;++a.turns;}}
  else if(time>=a.turnCooldown&&std::fabs(std::cos(a.heading))>.12f&&a.direction!=a.facing){a.turning=true;a.turnElapsed=0;a.turnFrom=a.facing;a.turnTo=a.direction;}
  a.rate=approach(a.rate,a.rateTarget,.06f*kDt);a.clock+=double(kDt)*a.rate*(.72f+.28f*a.speed/16);
 }
 void rayStep(){
  auto &a=ray;if(time>=a.next){a.next=time+rng.range(8,15);a.cruise=rng.range(7,10);a.rateTarget=rng.range(.85f,1.15f);}
  a.speed=approach(a.speed,a.cruise,kDt);follow(a,true);float target=std::atan2(std::sin(a.pathHeading)*.8f,std::cos(a.pathHeading)),e=wrap(target-a.heading);
  float wanted=(e<0?-1:1)*std::min(.48f,std::min(std::fabs(e)*1.6f,std::sqrt(2*.66f*std::fabs(e))));
  a.yawRate=approach(a.yawRate,wanted,.66f*kDt);a.heading+=a.yawRate*kDt;
  a.pitchRate=approach(a.pitchRate,clamp((std::sin(a.pathHeading)*.16f-a.pitch)*1.7f,-.11f,.11f),.24f*kDt);a.pitch+=a.pitchRate*kDt;
  a.rate=approach(a.rate,a.rateTarget,.04f*kDt);a.clock+=double(kDt)*a.rate;a.roll+=(.69f-a.yawRate*.6f-a.roll)*(1-std::exp(-kDt*1.5f));
 }
 void jellyStep(){
  auto &a=jelly;float distance=std::hypot(a.goalX-a.x,a.goalY-a.y);
  if(time>=a.next||distance<14){float best=-1e9f;for(int i=0;i<12;i++){float x=rng.range(37,203),y=rng.range(44,180),d=std::hypot(x-a.x,y-a.y),score=d+rng.range(0,35);if(score>best){best=score;a.goalX=x;a.goalY=y;}}
   a.next=time+rng.range(65,100);a.cruise=rng.range(1.5f,2);a.bellTarget=rng.range(.82f,1.18f);for(auto &v:a.targets)v=rng.range(.78f,1.22f);distance=std::hypot(a.goalX-a.x,a.goalY-a.y);}
  float speed=a.cruise*clamp(distance/22,.65f,1),pulse=-.10f*cosine(a.bellClock*kPi/2-.85f);
  a.vx=approach(a.vx,(a.goalX-a.x)/std::max(distance,1.0f)*speed+cx*.16f,.24f*kDt);
  a.vy=approach(a.vy,(a.goalY-a.y)/std::max(distance,1.0f)*speed+cy*.16f+pulse,.24f*kDt);a.x+=a.vx*kDt;a.y+=a.vy*kDt;
  a.bellRate=approach(a.bellRate,a.bellTarget,.035f*kDt);a.bellClock+=double(kDt)*a.bellRate;
  for(int i=0;i<8;i++){a.rates[i]=approach(a.rates[i],a.targets[i],.035f*kDt);a.clocks[i]+=double(kDt)*a.rates[i];}
  a.angle+=(-a.vx*.027f+cx*.04f-a.angle)*(1-std::exp(-kDt*.7f));
 }
 void step(){
  time=double(++steps)/60;
  if(time>=currentNext){tx=rng.range(-.45f,.45f);ty=rng.range(-.22f,.22f);currentNext=time+rng.range(8,19);grassTarget=rng.range(.75f,1.2f);}
  cx+=(tx-cx)*(1-std::exp(-kDt*.18f));cy+=(ty-cy)*(1-std::exp(-kDt*.18f));grassRate=approach(grassRate,grassTarget,.04f*kDt);grassClock+=double(kDt)*grassRate;
  rayStep();fishStep(0);fishStep(1);jellyStep();
  // Preserve the prototype's independent startup and RNG consumption order.
  for(auto &b:legacyBubbles){b.age+=kDt;b.y-=b.speed*kDt;b.x+=cx*.35f*kDt;if(b.y<-5)b=newBubble();}
 }
};
} // namespace reef
