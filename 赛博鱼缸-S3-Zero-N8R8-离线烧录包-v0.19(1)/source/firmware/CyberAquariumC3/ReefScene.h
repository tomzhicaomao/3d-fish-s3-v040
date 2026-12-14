#pragma once
#include "ReefArt.h"
#include "FastReefMath.h"

namespace reef {
inline Color mix(Color a,Color b,float u){u=clamp(u,0,1);return {uint8_t(a.r+(b.r-a.r)*u+.5f),uint8_t(a.g+(b.g-a.g)*u+.5f),uint8_t(a.b+(b.b-a.b)*u+.5f)};}
inline uint16_t rgb565(Color c){return ((c.r>>3)<<11)|((c.g>>2)<<5)|(c.b>>3);}
inline Color rgb888(uint16_t c){return {uint8_t((c>>11)*255/31),uint8_t(((c>>5)&63)*255/63),uint8_t((c&31)*255/31)};}
inline Color tint(const Style &s,Point p){
 const auto &g=s.gradient;if(!g.count)return s.color;Point d=g.to-g.from;
 float u=clamp(((p.x-g.from.x)*d.x+(p.y-g.from.y)*d.y)/std::max(1e-5f,d.x*d.x+d.y*d.y),0,1);
 int i=0;while(i<g.count-2&&u>g.stops[i+1].offset)++i;
 return mix(g.stops[i].color,g.stops[i+1].color,(u-g.stops[i].offset)/std::max(1e-5f,g.stops[i+1].offset-g.stops[i].offset));
}
struct Scratch {Point points[512];float cuts[128];};

// Stream one vector layer into the existing RGB565 canvas. No second framebuffer.
// Compact coverage + two-pixel halo replace the desktop Canvas shadow filters.
template<class Canvas> class Painter {
 Canvas &canvas;Scratch &scratch;
 uint32_t inkKey_=0;bool inkReady_=false;uint16_t levels_[9]{},halo_=0;
 void pixel(int x,int y,Color c,float alpha,bool opaque=false){
  if(x<0||y<0||x>=216||y>=216||alpha<=0)return;
  if(opaque&&alpha>=1){canvas.drawPixel(x,y,rgb565(c));return;}
  const uint16_t old=canvas.getPixel(x,y);
  if(opaque){canvas.drawPixel(x,y,rgb565(mix(rgb888(old),c,alpha)));return;}
  uint16_t v=rgb565({uint8_t(clamp(c.r*alpha,0,255)),uint8_t(clamp(c.g*alpha,0,255)),uint8_t(clamp(c.b*alpha,0,255))});
  uint16_t combined=(std::max(old>>11,v>>11)<<11)|(std::max((old>>5)&63,(v>>5)&63)<<5)|std::max(old&31,v&31);
  if(combined!=old)canvas.drawPixel(x,y,combined);
 }
 void stroke(Point a,Point b,const Style &s,float objectScale){
  // Fixed-point coverage rasterization: no sqrt/division per candidate pixel.
  Color c=tint(s,(a+b)*.5f);
  auto shade=[](Color color,float alpha){return rgb565({uint8_t(clamp(color.r*alpha,0,255)),uint8_t(clamp(color.g*alpha,0,255)),uint8_t(clamp(color.b*alpha,0,255))});};
  const float gain=s.power*(1.25f+.22f*clamp(s.width*objectScale,0,1)),haloGain=s.power*s.glow*.16f;
  // Adjacent segments usually have identical ink; RGB565/1-128 gain bins bound
  // the cache error while avoiding rebuilding 9 levels for every short segment.
  const uint32_t key=uint32_t(rgb565(c))|(uint32_t(clamp(gain*128,0,255))<<16)|(uint32_t(clamp(haloGain*128,0,255))<<24);
  if(!inkReady_||key!=inkKey_){Color light=mix(c,{255,255,255},.25f);for(int i=0;i<=8;i++)levels_[i]=shade(light,gain*i/8);halo_=shade(c,haloGain);inkKey_=key;inkReady_=true;}
  auto blend=[&](int x,int y,uint16_t v){if(!v||x<0||y<0||x>=216||y>=216)return;uint16_t old=canvas.getPixel(x,y);uint16_t combined=(std::max(old>>11,v>>11)<<11)|(std::max((old>>5)&63,(v>>5)&63)<<5)|std::max(old&31,v&31);if(combined!=old)canvas.drawPixel(x,y,combined);};
  a=a*.9f;b=b*.9f;const bool steep=std::fabs(b.y-a.y)>std::fabs(b.x-a.x);if(steep){std::swap(a.x,a.y);std::swap(b.x,b.y);}if(a.x>b.x)std::swap(a,b);
  const int major=int(std::lround(a.x*256)),run=int(std::lround(b.x*256))-major,minor=int(std::lround(a.y*256)),rise=int(std::lround(b.y*256))-minor;
  const int start=(major+128)/256,end=(major+run+128)/256,slope=run?rise*256/run:0;int fraction=minor+(start*256-major)*slope/256;
  for(int column=start;column<=end;column++){
   const int row=fraction>>8,coverage=std::min(8,((fraction&255)+16)>>5);
   auto put=[&](int offset,uint16_t value){if(steep)blend(row+offset,column,value);else blend(column,row+offset,value);};
   put(-1,halo_);put(0,levels_[8-coverage]);put(1,levels_[coverage]);put(2,halo_);fraction+=slope;
  }
 }
 void fill(const Point *pts,int n,const Style &s){
  float minY=240,maxY=0;for(int i=0;i<n;i++){minY=std::min(minY,pts[i].y);maxY=std::max(maxY,pts[i].y);}
  for(int y=std::max(0,int(std::ceil(minY*.9f)));y<=std::min(215,int(std::floor(maxY*.9f)));++y){
   const float py=y/.9f;int count=0;
   for(int i=0,j=n-1;i<n;j=i++){Point a=pts[j],b=pts[i];if((a.y>py)!=(b.y>py)){
    if(count<128)scratch.cuts[count++]=(a.x+(py-a.y)*(b.x-a.x)/(b.y-a.y))*.9f;
   }}
   std::sort(scratch.cuts,scratch.cuts+count);
   for(int i=0;i+1<count;i+=2)for(int x=std::max(0,int(std::ceil(scratch.cuts[i])));x<=std::min(215,int(std::floor(scratch.cuts[i+1])));++x)
    pixel(x,y,tint(s,{x/.9f,py}),s.fillAlpha*(s.opaque?1:.8f),s.opaque);
  }
 }
 public:
 explicit Painter(Canvas &c,Scratch &s):canvas(c),scratch(s){}
 void draw(const Point *pts,int n,const Style &s,float objectScale=1){
  if(n<2||s.power<.002f)return;
  if(s.fill)fill(pts,n,s);
  for(int i=1;i<n;i++)stroke(pts[i-1],pts[i],s,objectScale);
 }
 void line(Point a,Point b,const Style &s,float objectScale=1){stroke(a,b,s,objectScale);}
};

inline Point fishPoint(int kind,Point p,float phase){
 float rear=clamp((202-p.x)/184,0,1);
 float bend=(.35f+6.8f*rear*rear)*fastSin(phase-5.1f*rear);
 float slope=-(13.6f*rear*fastSin(phase-5.1f*rear)-5.1f*(.35f+6.8f*rear*rear)*fastCos(phase-5.1f*rear))/184;
 float normal=clamp((p.y-129)/46,-1.4f,1.4f),fin=kind?clamp((std::fabs(p.y-125)-35)/24,0,1):clamp((106-p.y)/29,0,1);
 float finWave=fin*1.65f*fastSin(phase-3.7f*rear-.8f);
 return {p.x-(p.y-129)*slope*.65f+normal*finWave*.3f,p.y+bend+finWave};
}
struct BellWarp {float phase,width,sine,bob,topRipple;};
inline BellWarp bellWarp(double t){float a=phaseOf(t,kPi/2);return {a,1+.105f*fastCos(a-.35f),fastSin(a),3.4f*fastSin(a-.5f),fastSin(a+.8f)};}
inline Point bellPoint(Point p,const BellWarp &warp){
 float a=warp.phase,r=(p.x-120)/56,edge=clamp((p.y-54)/30,0,1);
 return {120+(p.x-120)*warp.width+1.8f*warp.sine*edge,
  82+(p.y-82)*(1+.17f*warp.sine)+warp.bob+edge*4.5f*fastSin(a-1.85f*r)+1.6f*r*r*(1-edge)*warp.topRipple};
}
struct StrandSpec {float length,amp,phase,n,m,lean;};
static constexpr StrandSpec strands[]={{112,24,.2f,2,3,-5},{129,26,2.6f,2,4,4},{121,23,4.3f,3,2,-3},{126,27,1.4f,2,3,6},{112,25,3.5f,3,4,-4},{103,24,5.4f,2,3,4}};
inline Point strandPoint(int i,float u,float a,Point r,float &depth){
 const auto &s=strands[i];
 float w=s.amp*fastSin(s.n*a-5.8f*u+s.phase)+8.5f*fastSin(s.m*a-9.5f*u+s.phase*.61f)+4*fastSin(a-2*u);
 depth=fastSin(s.n*a-3.2f*u+s.phase+1.2f);
 return {r.x+s.lean*u+unitCurve(u,strandEnvelope)*w,r.y+s.length*u+u*u*5*fastSin(s.n*a-3.7f*u+s.phase+.7f)+2.2f*u*fastSin(3*a-4*u+s.phase)};
}

class Scene {
 public:
 World world;Scratch scratch{};
 uint32_t backgroundUs=0,animalsUs=0;
 void reset(uint32_t seed){world.reset(seed);}
 void update(float dt){world.advance(dt);}
 template<class Canvas> void render(Canvas &canvas){
  render(canvas,[](){return uint32_t(0);});
 }
 template<class Canvas,class Clock> void render(Canvas &canvas,Clock clock){
  canvas.fillScreen(0);Painter<Canvas> pen(canvas,scratch);
  uint32_t start=clock();drawBackground(pen);uint32_t middle=clock();drawAnimals(pen);uint32_t finish=clock();
  backgroundUs=middle-start;animalsUs=finish-middle;
 }
 // The same geometry stream is available to host verification without a display.
 template<class Pen> void draw(Pen &pen){
  drawBackground(pen);drawAnimals(pen);
 }
 private:
 template<class Pen> void drawBackground(Pen &pen){bubbles(pen);grass(pen);bottom(pen);}
 template<class Pen> void drawAnimals(Pen &pen){jelly(pen);fish(pen,1);ray(pen);fish(pen,0);}
 struct RayTransform {Vec3 forward,right,normal;float x,y,z,phase;} rayTransform_{};
 float jellyCos_=1,jellySin_=0;
 Point *points(){return scratch.points;}
 template<class Pen> void art(Pen &pen,const ArtLayer &l){
  const float amplitude=l.sway==1?fastSin(phaseOf(world.grassClock,.37))*.48f+world.cx*.9f:
    l.sway==2?fastSin(phaseOf(world.grassClock,.33,1.9))*.48f+world.cx*.7f:0;
  for(int i=0;i<l.count;i++){
   Point p{l.points[i].x/16.0f,l.points[i].y/16.0f};
   if(l.sway==1){float u=clamp((226-p.y)/35,0,1);p.x+=u*u*amplitude;}
   if(l.sway==2){float u=clamp((227-p.y)/55,0,1);p.x+=u*u*amplitude;}
   points()[i]=p;
  }
  pen.draw(points(),l.count,l.style);
 }
 template<class Pen> void bottom(Pen &pen){for(const auto &l:bottomArt)art(pen,l);}
 template<class Pen> void fish(Pen &pen,int kind){
  const auto &a=world.fish[kind];float u=a.turning?clamp(a.turnElapsed/.24f,0,1):0,side=a.turning?smooth(std::fabs(u-.5f)/.31f):1,front=1-side;
  int dir=a.turning?(u<.5f?a.turnFrom:a.turnTo):a.facing;float width=a.turning?.72f+.28f*std::fabs(fastCos(kPi*u)):1,pitch=fastSin(a.heading)*dir*.17f,co=fastCos(pitch),si=fastSin(pitch);
  const float phase=phaseOf(a.clock,kind?kTau:kTau*1.5,kind?1.7:0);
  const ArtLayer *layers=kind?angelArt:clownArt;int count=kind?sizeof(angelArt)/sizeof(ArtLayer):sizeof(clownArt)/sizeof(ArtLayer);
  for(int k=0;k<count;k++){const auto &l=layers[k];for(int i=0;i<l.count;i++){
   Point q=fishPoint(kind,{l.points[i].x/16.0f,l.points[i].y/16.0f},phase);float rear=clamp((170-q.x)/155,0,1),kick=a.turning?fastSin(kPi*u)*rear*rear*5:0;
   float x=(q.x-120)*.18f*dir*width,y=(q.y-129+kick)*.18f;points()[i]={a.x+x*co-y*si,a.y+x*si+y*co};
  }Style style=l.style;style.power*=side;style.fillAlpha=side;pen.draw(points(),l.count,style,.18f);}
  if(front<.002f)return;
  float rx=kind?5.1f:4.2f,ry=kind?7.1f:5.3f;Color c=kind?Color{36,192,255}:Color{255,114,22},accent=kind?Color{255,199,51}:Color{255,231,189};
  Style s{c,.95f*front,.75f,.85f};ellipse(pen,{a.x,a.y},rx,ry,s,32);
  s.color=accent;s.power=.8f*front;s.width=.65f;for(int i=0;i<=16;i++){float v=i/16.0f;points()[i]={a.x+(v-.5f)*rx*1.3f,a.y-ry*.35f-fastSin(v*kPi)};}pen.draw(points(),17,s);
  s.color={255,238,213};s.power=.85f*front;s.width=.55f;ellipse(pen,{a.x-rx*.45f,a.y-ry*.07f},.55f,.7f,s,12);ellipse(pen,{a.x+rx*.45f,a.y-ry*.07f},.55f,.7f,s,12);
  s.color=c;s.power=.5f*front;Point mouth[]={{a.x-rx*.2f,a.y+ry*.4f},{a.x,a.y+ry*.48f},{a.x+rx*.2f,a.y+ry*.4f}};pen.draw(mouth,3,s);
 }
 Point jellyTransform(Point p){float x=(p.x-120)*.18f,y=(p.y-120)*.18f,co=jellyCos_,si=jellySin_;return {world.jelly.x+x*co-y*si,world.jelly.y+x*si+y*co};}
 template<class Pen> void jelly(Pen &pen){
  const auto &a=world.jelly;jellyCos_=fastCos(a.angle);jellySin_=fastSin(a.angle);
  const BellWarp cap=bellWarp(a.bellClock);
  for(int i=0;i<6;i++){Point actual=bellPoint(rimAnchors[i],cap);const float phase=phaseOf(a.clocks[i],kTau/12);
   for(int k=0;k<6;k++){float depth=0;for(int j=0;j<=12;j++){float u=(k+j/12.0f)/6,d;Point p=strandPoint(i,u,phase,actual,d);depth+=d;p.x+=unitCurve(u,currentEnvelope)*world.cx*8;points()[j]=jellyTransform(p);}depth/=13;
    Style s{{255,uint8_t(std::lround(120+22*depth)),uint8_t(std::lround(207-18*depth))},.78f+.14f*depth,1.3f*(1-.5f*(k+.5f)/6),1};pen.draw(points(),13,s,.18f);}
  }
  for(int i=0;i<2;i++){Point r=bellPoint(rimAnchors[6+i],cap);float p=phaseOf(a.clocks[6+i],kTau/12);
   for(int j=0;j<=40;j++){float u=j/40.0f;points()[j]=jellyTransform({r.x+u*(8*fastSin(3*p-8*u+i*2)+6*fastSin(2*p-4*u+i)),r.y+55*u+3*u*fastSin(3*p-6*u+i)});}Style s{{255,172,222},.63f,1.1f,.8f};pen.draw(points(),41,s,.18f);
  }
  for(const auto &l:bellArt){for(int i=0;i<l.count;i++)points()[i]=jellyTransform(bellPoint({l.points[i].x/16.0f,l.points[i].y/16.0f},cap));pen.draw(points(),l.count,l.style,.18f);}
 }
 void prepareRay(){
  const auto &a=world.ray;auto &pose=rayTransform_;
  pose.phase=phaseOf(a.clock,3.1);
  Vec3 f{fastCos(a.pitch)*fastCos(a.heading),fastSin(a.pitch),fastCos(a.pitch)*fastSin(a.heading)};
  float h=std::hypot(f.x,f.z);Vec3 r=h>=.06f?Vec3{f.z/h,0,-f.x/h}:Vec3{1,0,0};Vec3 up{f.y*r.z,f.z*r.x-f.x*r.z,-f.y*r.x};
  float co=fastCos(a.roll),si=fastSin(a.roll);pose.forward=f;
  pose.right={r.x*co+up.x*si,r.y*co+up.y*si,r.z*co+up.z*si};
  pose.normal={-r.x*si+up.x*co,-r.y*si+up.y*co,-r.z*si+up.z*co};
  pose.z=-10+world.cx*6;float projection=235/(pose.z+235);
  pose.x=(a.x-102)/(.78f*projection);pose.y=(a.y-74)/(.78f*projection);
 }
 Point rayProject(Vec3 v,bool deform=true){
  const auto &pose=rayTransform_;
  if(deform){float u=std::min(std::fabs(v.y)/42,1.0f),longitudinal=(20-v.x)/42;
   float flap=std::sqrt(u)*u*18*fastSin(pose.phase-u*1.65f-longitudinal*.9f),dome=u<.36f?(1-u/.36f)*3.5f*fastCos(clamp(v.x/22,-1,1)*1.45f):0;
   v.y*=1-(flap/20)*(flap/20)*.16f;v.z+=flap+dome;}
  const auto &f=pose.forward;const auto &r=pose.right;const auto &n=pose.normal;
  Vec3 w{pose.x+f.x*v.x+r.x*v.y+n.x*v.z,pose.y+f.y*v.x+r.y*v.y+n.y*v.z,pose.z+f.z*v.x+r.z*v.y+n.z*v.z};
  float p=235/std::max(65.0f,w.z+235);return {102+w.x*p*.78f,74+w.y*p*.78f};
 }
 template<class Pen> void ray(Pen &pen){
  prepareRay();
  float brightness=clamp(1-(-10+world.cx*6+20)/220,.62f,1);
  for(const auto &l:rayArt){for(int i=0;i<l.count;i++)points()[i]=rayProject(l.points[i]);Style s{rgb888(l.color),l.alpha/255*brightness,l.glow?.95f:.65f,l.glow?1.0f:.6f};pen.draw(points(),l.count,s);}
  Point last=rayProject({-24,0,0});float phase=phaseOf(world.ray.clock,3.1*1.15);
  for(int i=1;i<=9;i++){float u=i/9.0f,s=fastSin(phase-u*4.2f);Point p=rayProject({-24-i*4.5f,u*5*s,u*3*s},false);Style ink{rgb888(i<6?0x2f3f:0x457),brightness*210/255*(1-u*.58f),i<5?.95f:.65f,i<5?1.0f:.6f};pen.line(last,p,ink);last=p;}
  Style eye{{226,255,255},.9f,1,.6f};for(Vec3 v:rayEyes){Point p=rayProject(v);pen.line(p,{p.x+.12f,p.y},eye);}
 }
 template<class Pen> void ellipse(Pen &pen,Point c,float rx,float ry,const Style &s,int n){for(int i=0;i<=n;i++){float a=i*kTau/n;points()[i]={c.x+fastCos(a)*rx,c.y+fastSin(a)*ry};}pen.draw(points(),n+1,s);}
 template<class Pen> void bubbles(Pen &pen){
  static constexpr Color palette[]={{255,79,176},{139,108,255},{65,213,255},{255,207,83}};
  for(int j=0;j<8;j++){
   float lifetime=39+noise(world.seed,j,0,311)*23;double clock=world.time+noise(world.seed,j,0,313)*lifetime;int generation=int(std::floor(clock/lifetime));float u=float(clock/lifetime-generation),age=u*lifetime;
   auto n=[&](int salt){return noise(world.seed,j,generation,salt);};float radius=(1.9f+n(317)*2.5f)*(1+.025f*fastSin(age*.6f+j));
   float x=20+n(319)*200+fastSin(age*.23f+n(331)*kTau)*3+u*(n(337)-.5f)*8+world.cx*3,y=246-264*u;if(y<radius+2||y>238-radius)continue;
   float fade=smooth(age/2.5f)*smooth((lifetime-age)/3)*smooth((y-radius-2)/12)*smooth((238-radius-y)/12);int rotation=int(n(349)*4);
   Style s{{172,180,238},(.40f+n(347)*.12f)*fade,.64f,.38f,true,.065f*fade};s.gradient.from={x-radius,y-radius};s.gradient.to={x+radius,y+radius};s.gradient.count=4;
   for(int k=0;k<4;k++)s.gradient.stops[k]={k==0?0:k==1?.33f:k==2?.67f:1,palette[(k+rotation)%4]};
   ellipse(pen,{x,y},radius,radius,s,24);
   Style glint{{221,234,255},s.power*.72f,.43f,.12f};for(int k=0;k<=8;k++){float a=-2.60f+k/8.0f*.62f;points()[k]={x+fastCos(a)*radius*.74f,y+fastSin(a)*radius*.74f};}pen.draw(points(),9,glint);
  }
  for(int stream=0;stream<2;stream++)for(int j=0;j<3;j++){
   float period=stream?41.3f:34.7f;double clock=world.time+(stream?4:13)-j*.95;int gen=int(std::floor(clock/period));float age=clock-gen*period;if(age>=26)continue;
   float n=noise(world.seed,stream*3+j,gen),u=age/26,x=(stream?218:24)+(n-.5f)*2+fastSin(age*.38f+n*kTau)*.85f+u*u*world.cx*7,y=226-214*u,r=.68f+n*.53f;
   Style s{{78,166,187},smooth(age/1.6f)*smooth((26-age)/2.8f)*.18f,.50f,.25f};ellipse(pen,{x,y},r,r,s,12);
  }
  for(int j=0;j<6;j++){
   float lifetime=13+noise(world.seed,j,0,71)*9;double clock=world.time+noise(world.seed,j,0,89)*lifetime;int gen=int(std::floor(clock/lifetime));float u=clock/lifetime-gen;
   auto n=[&](int salt){return noise(world.seed,j,gen,salt);};float x=30+n(101)*180+u*((n(103)-.5f)*12+world.cx*5),y=32+n(107)*156+u*(-3-n(109)*7+world.cy*4),fade=fastSin(kPi*u);Style s{{114,164,178},fade*fade*(.10f+n(113)*.035f),.48f,.08f};pen.line({x-.12f,y},{x+.12f,y-.08f},s);
  }
 }
 template<class Pen> void grass(Pen &pen){
  static constexpr float specs[][6]={{9,48,1.25f,.11f,.4f,.74f},{15,80,1.85f,.13f,1.7f,.66f},{21,61,1.60f,.07f,3.8f,.82f},{28,71,2.10f,.05f,4.9f,.57f},{19,40,1.45f,.16f,2.7f,.96f},{35,45,1.65f,.06f,.8f,.86f},{230,45,1.20f,.12f,2.2f,.69f},{224,74,1.80f,.10f,3.1f,.61f},{218,58,1.55f,.05f,5.4f,.83f},{212,65,2,.08f,.6f,.73f},{221,37,1.35f,.16f,4.2f,1.02f},{205,43,1.60f,.04f,1.4f,.90f},{93,22,1.15f,.10f,2.4f,.82f},{101,41,1.50f,.06f,.9f,.68f},{109,30,1.30f,.08f,4,.91f},{116,36,1.45f,.03f,5.3f,.75f},{128,26,1.20f,.09f,1.8f,.88f},{137,44,1.55f,.04f,3.2f,.64f},{145,20,1.10f,.12f,.3f,.97f}};
  for(int j=0;j<19;j++){
   const auto &s=specs[j];float anchor=s[0],height=s[1],halfWidth=s[2],lean=s[3],phase=s[4],freq=s[5],inward=anchor<120?1:-1,rootY=228+(j%3)*.6f;
   bool central=anchor>60&&anchor<178;float amp=std::min(central?6.2f:11.5f,(inward>0?anchor-5:235-anchor)-halfWidth),curl=central?1.6f+(j%3)*.45f:2.3f+(j%3)*.75f;
   const float primaryPhase=phaseOf(world.grassClock,freq,phase),secondaryPhase=phaseOf(world.grassClock,freq*1.43f,phase*1.61f),edgePhase=phaseOf(world.grassClock,-.6,phase);
   auto center=[&](float u){float primary=fastSin(primaryPhase-u*(2.1f+j*.055f)),secondary=fastSin(secondaryPhase-u*4.2f),hook=fastSin(kPi*smooth((u-.70f)/.30f))*curl;
    return Point{anchor+inward*(height*lean*u+hook)+unitCurve(u,grassEnvelope)*(amp*(.76f*primary+.24f*secondary)+world.cx*3),rootY-height*u+u*u*fastSin(primaryPhase-u*2.4f)*1.35f+smooth((u-.86f)/.14f)*1.25f};};
   Point centers[25],edges[25];
   for(int k=0;k<=24;k++)centers[k]=center(k/24.0f);
   for(int k=0;k<=24;k++){float u=k/24.0f;Point d=centers[std::min(24,k+1)]-centers[std::max(0,k-1)];float len=std::max(.001f,length(d)),w=grassWidths[k]*halfWidth*(.96f+.04f*fastSin(u*19+edgePhase));edges[k]=Point{-d.y/len,d.x/len}*w;}
   Style ink{{114,181,65},.31f+(j%3)*.018f,.64f,.38f,true,.075f};ink.gradient={Point{anchor,rootY},center(1),4,{{0,{40,117,57}},{.40f,{83,172,57}},{.75f,{167,207,68}},{1,{238,221,110}}}};
   for(int k=0;k<=24;k++){points()[k]=centers[k]-edges[k];points()[49-k]=centers[k]+edges[k];}points()[50]=points()[0];pen.draw(points(),51,ink);
   ink.fill=false;ink.power=.17f;ink.width=.43f;ink.glow=.18f;pen.draw(centers+2,21,ink);
   if(j%3==1){ink.power=.16f;ink.width=.42f;ink.glow=.16f;for(int k=12;k<=22;k++)points()[k-12]=centers[k]+edges[k]*.8f;pen.draw(points(),11,ink);}
  }
 }
};
} // namespace reef
