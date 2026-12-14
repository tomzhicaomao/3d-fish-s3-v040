#pragma once

// P, sn and cs are shared with the RGB565 renderer.
namespace jellychase {
inline float unit(float x) { return std::max(0.f, std::min(1.f, x)); }
inline float mix(float a, float b, float u) { return a + (b-a)*u; }
inline float ramp(float t, float a, float b) {
  const float u=unit((t-a)/(b-a));
  return u*u*(3-2*u);
}
inline float hop(float t, float a, float b) {
  return t>a&&t<b ? sn(tau*.5f*(t-a)/(b-a)) : 0;
}

struct Key { float t,x,speed; };
constexpr Key kSpongeRoute[] = {
  {0,67,5.5f},{4.77f,171,0},{5.33f,169,-10.3f},{10.67f,66,0},{11.30f,71,16},
  {13.62f,113,19},{15.15f,151,15},{16.32f,161,0},{20.68f,161,0},{22.96f,65,0},{24,67,5.5f}
};
constexpr Key kPatrickRoute[] = {
  {0,32,0},{.85f,32,0},{2.50f,55,22},{4.80f,108,23},{6.35f,158,0},
  {7.65f,148,-17},{10.25f,113,-18},{12.25f,89,0},{13.55f,92,6},{15.15f,107,15},
  {16.70f,114,0},{20.48f,114,0},{22.56f,32,0},{24,32,0}
};
inline Key position(float t, const Key *keys, unsigned count) {
  unsigned i=0;
  while(i+2<count&&t>keys[i+1].t) ++i;
  const auto a=keys[i], b=keys[i+1];
  const float span=b.t-a.t,u=unit((t-a.t)/span),u2=u*u,u3=u*u2;
  return {t,(2*u3-3*u2+1)*a.x+(u3-2*u2+u)*span*a.speed+
    (-2*u3+3*u2)*b.x+(u3-u2)*span*b.speed,
    ((6*u2-6*u)*(a.x-b.x)+(3*u2-4*u+1)*span*a.speed+(3*u2-2*u)*span*b.speed)/span};
}
struct Pose {
  float x,y,angle,sx=1,sy=1,dir=1,facing=1,front=0,stride=0,knee=0,cheer=0,happy=0,blink=0;
};
inline Pose actor(float t, bool star, uint32_t cycle) {
  const auto p=star?position(t,kPatrickRoute,sizeof(kPatrickRoute)/sizeof(Key)):
    position(t,kSpongeRoute,sizeof(kSpongeRoute)/sizeof(Key));
  const float lag=star?.29f:0, run=unit(std::fabs(p.speed)/16);
  const float cheer=ramp(t,15.76f+lag,16.46f+lag)*(1-ramp(t,19.59f+lag,20.36f+lag));
  constexpr float turns[][4]={{4.77f,10.67f,20.68f,22.96f},{6.35f,12.25f,20.48f,22.56f}};
  float facing=1,front=cheer;
  const auto &edges=turns[star];
  for(int i=0;i<4;++i){
    const float edge=edges[i];
    facing-=(i%2?-2:2)*ramp(t,edge-.22f,edge+.22f);
    front=std::max(front,1-unit(std::fabs(t-edge)/.30f));
  }
  const bool plannedLeft=(t>edges[0]&&t<edges[1])||(t>edges[2]&&t<edges[3]);
  const float dir=(std::fabs(p.speed)>.01f?p.speed<0:plannedLeft)?-1:1;
  uint32_t seed=(cycle+1)*0x85ebca6bu ^ (star?2u:1u)*0x9e3779b9u;
  seed=(seed^(seed>>16))*0x7feb352du;
  const float phaseOffset=float(seed>>8)*(tau/16777216);
  const float flow=ramp(t,0,.72f)*(1-ramp(t,23.25f,24));
  const float phase=tau*(t*(star?1.25f:1.875f)+(star?.29f:0))+
    flow*(.67f*sn(t*(star?1.82f:2.21f)+phaseOffset)+.27f*sn(t*3.12f-phaseOffset));
  const float wave=sn(phase),opposing=cs(phase),up=std::max(0.f,opposing);
  const float bounce=run*(star?1+6.6f*up*up:1.5f+3.5f*wave*wave);
  const float chaseJump=star?
    9*hop(t,1.44f,2.10f)+11*hop(t,6.61f,7.35f)+13*hop(t,14.96f,15.93f):
    7*hop(t,2.32f,2.89f)+10*hop(t,8.58f,9.26f)+17*hop(t,14.61f,15.64f);
  const float pass=star?hop(t,5.65f,6.48f):hop(t,11.92f,12.78f);
  const float cheerWave=.5f+.5f*sn(tau*(t*(star?1.31f:1.65f)+(star?.34f:0)));
  const float lift=chaseJump+(star?24:26)*pass*pass+cheer*(star?17:13)*cheerWave*cheerWave;
  const float landing=run*(star?.072f*std::max(0.f,-opposing):.042f*(1-wave*wave));
  const float size=.91f*(star?1.075f:1);
  const float blink=unit((std::fabs(sn(tau*(t/6+(star?.024f:0))))-.987f)*76)*(1-cheer);
  return {p.x,207-(star?28:33.2f)*size-bounce-lift,
    p.speed*.0035f+run*wave*(star?.102f:.047f)+cheer*opposing*.055f,
    size*(1+landing-.035f*front),size*(1-landing+.075f*unit(lift/17)),dir,facing,front,
    wave*run*(star?.79f:1)+cheer*(cheerWave-.45f)*.38f,opposing*run,cheer,
    std::max(cheer,ramp(t,14.63f,15.10f)*(1-ramp(t,15.50f,15.90f))*.66f),blink};
}
inline P world(const Pose &p, P local) {
  const float x=local.x*p.sx*p.dir,y=local.y*p.sy,c=cs(p.angle),s=sn(p.angle);
  return {p.x+x*c-y*s,p.y+x*s+y*c};
}
struct Net {P hand,grip,rim;float tilt;};
struct Frame {float t; Pose sponge,patrick; Net net; P jelly,other; bool caught;};
inline Frame motion(uint32_t ms, uint32_t cycle=0) {
  const uint32_t storyMs=(ms%kLoopMs)*24000u/kLoopMs;
  const float t=storyMs*.001f,p=t*(tau/24);
  Frame f{};f.t=t;f.sponge=actor(t,false,cycle);f.patrick=actor(t,true,cycle);
  const auto &s=f.sponge;
  const float windup=ramp(t,13.73f,14.42f)*(1-ramp(t,14.42f,15.09f));
  const float swing=ramp(t,14.57f,15.13f)*(1-ramp(t,15.42f,16.16f));
  const float hold=ramp(t,15.20f,16)*(1-ramp(t,20,20.62f));
  const float local=s.facing*s.dir;
  auto &n=f.net;
  n.hand={local*(25+3*swing-9*windup),-12-10*swing-12*hold+s.stride*(3-2*hold)-1.5f*s.cheer};
  n.grip=world(s,n.hand);
  n.rim=world(s,{n.hand.x+local*(10+11*swing-19*windup+4*hold),n.hand.y-26-9*swing-5*hold});
  n.tilt=std::max(-.58f,std::min(.58f,(n.rim.x-n.grip.x)/43));
  const P free{120+64*sn(p*2-.57f)+9*sn(p*5),111+12*cs(p*2+.28f)+7*sn(p*4)};
  const float enter=ramp(t,15.13f,15.46f), join=ramp(t,14.63f,15.28f)*(1-ramp(t,20.04f,21.19f));
  f.jelly=lerp(free,{n.rim.x,n.rim.y-8+14*enter},join);
  f.other={108+44*sn(p*2+1.43f)+24*sn(p),80+14*sn(p*3+1.4f)};
  f.caught=storyMs>=15220&&storyMs<20100;
  return f;
}
} // namespace jellychase
