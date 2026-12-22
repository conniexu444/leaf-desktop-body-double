// One renderer for RGB565 hardware, the phone canvas and the desktop preview.
// Coordinates are physical pixels. The extra sky on the phone extends both sides.
#include "Scene.h"
#ifdef __wasm__
extern "C" float sinf(float);
static float sqrtf(float x) { return __builtin_sqrtf(x); }
static float floorf(float x) { return __builtin_floorf(x); }
static float fabsf(float x) { return __builtin_fabsf(x); }
#else
#include <math.h>
#endif

namespace Leaf {
namespace {
using Color = uint32_t;
constexpr float pi = 3.14159265f;
constexpr Color ink = 0x164627, face = 0x14291b, blush = 0xffabb4, cream = 0xfffbdc;
constexpr Color pet = 0x88da8c, shoot = 0xbaf194;
int low(int a,int b) {return a<b?a:b;}
int high(int a,int b) {return a>b?a:b;}
int roundPx(float n) {return (int)floorf(n+.5f);}
float clip(float a) {return a<0?0:a>1?1:a;}
float ease(float a,float b,float x) {
  float t=clip((x-a)/(b-a));
  return t*t*(3-2*t);
}
float curve(float a,float b,float c,float t) {
  return ease(a,b,t)*(1-ease(b,c,t));
}
float cycle(float t,float period) {return t-floorf(t/period)*period;}
float wave(float t) {return .5f+.5f*sinf(t);}
unsigned randAt(unsigned n) {
  n = (n ^ (n>>16))*0x7feb352d;
  n = (n ^ (n>>15))*0x846ca68b;
  return n ^ (n>>16);
}
Color blend(Color a,Color b,float f) {
  unsigned k=(unsigned)(clip(f)*256);
  return ((((a&0xff00ff)*(256-k)+(b&0xff00ff)*k)>>8)&0xff00ff) |
         ((((a&0xff00)*(256-k)+(b&0xff00)*k)>>8)&0xff00);
}
uint16_t pack(Color c) {return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);}

struct Canvas {
  uint16_t *data;
  int w;
  void box(int x,int y,int width,int height,Color c) {
    int end=low(w,x+width),bottom=low(240,y+height);
    x=high(0,x);
    if(x>=end)return;
    uint16_t color=pack(c);
    for(int j=high(0,y);j<bottom;j++) {
      auto row=data+j*w;
      for(int i=x;i<end;i++)row[i]=color;
    }
  }
  void oval(int x,int y,int rx,int ry,Color c,int step=2) {
    if(rx<1||ry<1)return;
    for(int j=-ry;j<ry;j+=step) {
      int rowHeight=low(step,ry-j);
      float h=(j+rowHeight*.5f)/ry;
      int a=roundPx(rx*sqrtf(1-h*h)/step)*step;
      box(x-a,y+j,a*2,rowHeight,c);
    }
  }
  void panel(int x,int y,int width,int height,Color c,int step=3) {
    box(x+2*step,y,width-4*step,height,c);
    box(x+step,y+step,width-2*step,height-2*step,c);
    box(x,y+2*step,width,height-4*step,c);
  }
  void sparkle(int x,int y,int r,Color c) {
    box(x-1,y-r,2,2*r+1,c);box(x-r,y-1,2*r+1,2,c);
    if(r>=5)box(x-2,y-2,4,4,c);
  }
  void heart(int x,int y,int s) {
    const uint8_t rows[]={54,127,127,62,28,8};
    for(int j=0;j<6;j++)for(int i=0;i<7;i++)
      if(rows[j]&(1<<i))box(x+(i-3)*s,y+(j-3)*s,s,s,0xff7591);
    box(x-2*s,y-2*s,s,s,0xffc3ca);
  }
};

struct Light {
  Color top,bottom,cloud,shade,city,farHill,hill,grass;
};
constexpr Light noon={0x8acaff,0xdaf5ff,0xfffef3,0xd0ebf9,0x8bbcd6,0x9dd992,0xb6eb88,0x71bf73};
constexpr Light morning={0x83c6fa,0xfff5cd,0xfffbed,0xc5e0ed,0x86b6c9,0x8fcca0,0xb5e78e,0x6eb77a};
constexpr Light afternoon={0x90baf4,0xffe2ab,0xfff5dc,0xffdab7,0xa1a7bd,0xa6c189,0xc1e380,0x81b36b};
constexpr Light dawn={0x889de4,0xffc597,0xffecdb,0xffb7a8,0x9f82a4,0x8bb198,0xb2da85,0x71ad75};
constexpr Light dusk={0x7558b2,0xff975d,0xffdcab,0xf08b9c,0x936483,0x709489,0x96b677,0x4b816a};
constexpr Light night={0x192857,0x6365a1,0x65679c,0x50548c,0x3b4775,0x345e68,0x427d71,0x26585c};
constexpr Light wet={0x7897bb,0xc2d9e2,0xdfe8ee,0xadbed5,0x839cb2,0x729f8e,0x94cb8a,0x539476};
Light mix(Light a,Light b,float k) {
  return {blend(a.top,b.top,k),blend(a.bottom,b.bottom,k),blend(a.cloud,b.cloud,k),
          blend(a.shade,b.shade,k),blend(a.city,b.city,k),blend(a.farHill,b.farHill,k),
          blend(a.hill,b.hill,k),blend(a.grass,b.grass,k)};
}

// Use the local solar day rather than fixed wall-clock hours. The distance
// to the horizon is in minutes, so twilight keeps its pace in all seasons.
struct Sky {
  Light p;
  float daylight,gold,cloudCover,day,distance,warmth;
  int sunX,sunY;
  bool evening;
  Sky(const Scene &s) {
    day=clip((s.minute-s.rise)/high(1,s.set-s.rise));
    evening=day>=.5f;
    distance=evening?s.set-s.minute:s.minute-s.rise;
    daylight=ease(-49,5,distance);
    gold=1-ease(0,80,distance);
    cloudCover=s.weather==Clear?0:s.weather==Fair?.18f:s.weather==Cloudy?.55f:
               s.weather==Storm?1:s.weather==Snow?.6f:.83f;
    float side=ease(.02f,.44f,fabsf(day-.5f));
    Light highSun=mix(noon,evening?afternoon:morning,side);
    Light hour=mix(highSun,evening?dusk:dawn,gold);
    p=mix(night,mix(hour,wet,cloudCover),daylight);
    if(s.weather==Storm)p=mix(p,night,.28f);
    if(seasonAt(s.day)==Winter) {
      p.farHill=blend(p.farHill,0x83acb2,.32f*daylight);
      p.hill=blend(p.hill,0xc9e5de,.55f*daylight);
      p.grass=blend(p.grass,0x709d9d,.48f*daylight);
    }else if(seasonAt(s.day)==Autumn) {
      p.farHill=blend(p.farHill,0xc7854c,.56f*daylight);
      p.hill=blend(p.hill,0xeacd7a,.56f*daylight);
      p.grass=blend(p.grass,0xcb8e56,.47f*daylight);
    }
    warmth=gold*(1-cloudCover)*daylight;
    // Bend the path inward while climbing to keep the rays inside the bezel.
    float horizon=1-ease(0,65,distance);
    sunX=roundPx(68*(2*day-1)+(evening?24:-24)*horizon);
    // At rise and set the disk is partially occulted by the rooftops.
    sunY=34+roundPx(12*(1-sinf(day*pi))+9*gold+111*(1-ease(-24,48,distance)));
  }
  Color gradient(int y) const {
    Color base=blend(p.top,p.bottom,ease(-24,162,y));
    Color band=evening?0xff8c99:0xffbfbb;
    return blend(base,band,warmth*.61f*curve(15,81,138,y));
  }
};

void cloud(Canvas c,int x,int y,int k,const Light &p) {
  c.panel(x-16*k,y-3*k,32*k,7*k,p.shade,k);
  c.panel(x-16*k,y-4*k,32*k,6*k,p.cloud,k);
  c.panel(x-11*k,y-7*k,10*k,8*k,p.cloud,k);
  c.panel(x-5*k,y-11*k,11*k,12*k,p.cloud,k);
  c.panel(x+5*k,y-7*k,7*k,8*k,p.cloud,k);
  c.box(x-12*k,y+5*k,8*k,k,p.shade);
}
void sun(Canvas c,int x,int y,float t,const Sky &sky) {
  Color yellow=blend(0xffea9b,0xfff6b8,sky.gold);
  int radius=15+roundPx(4*sky.gold);
  c.oval(x,y,radius,radius,yellow,3);
  float rays=ease(9,34,sky.distance);
  if(rays<=0)return;
  for(int i=0;i<8;i++) {
    int d=radius+roundPx(rays*(8+2*sinf(t*2+i*.8f)));
    int dx=roundPx(sinf(i*pi/4)*d),dy=roundPx(sinf((i+2)*pi/4)*d);
    int length=roundPx(3*rays);
    for(int j=-1;j<=1;j++)
      c.box(x+dx-2+j*(dx>0?length:dx<0?-length:0),y+dy-2+j*(dy>0?length:dy<0?-length:0),5,5,yellow);
  }
}
struct Crescent {
  int x,y,r;
  Crescent(int mid,const Scene &s) {
    // Keep the disk inside the bezel and out of the way of the countdown,
    // notification cards and moving sprout. The small version has the same arc.
    float card=s.thirsty?1:s.signAmount;
    float timer=s.thirsty?0:s.timerAmount;
    x=mid+roundPx(45-7*timer-5*card);
    y=roundPx(34+1.5f*sinf(.7f*s.time)+2*timer-9*card);
    r=roundPx(16-5*timer-6*card);
  }
  void draw(Canvas c,Color light) const {
    for(int j=-r;j<r;j+=2) {
      float v=j+1;
      int half=roundPx(sqrtf(float(r*r)-v*v));
      int edge=half;
      float offset=v+.30f*r,cut=.90f*r;
      if(fabsf(offset)<cut)
        edge=low(half,roundPx(.44f*r-sqrtf(cut*cut-offset*offset)));
      // The lower arc continues below the cutout all the way to the rim.
      c.box(x-half,y+j,half+edge,2,light);
    }
    c.sparkle(x+roundPx(.67f*r),y-roundPx(.49f*r),high(2,r/3),light);
  }
};
void moon(Canvas c,const Scene &s,const Sky &sky) {
  float amount=1-ease(-43,-16,sky.distance);
  if(amount<=0||s.weather>Cloudy||(!s.thirsty&&s.action==Breathe))return;
  Crescent disk(c.w/2,s);
  disk.draw(c,blend(sky.gradient(disk.y),0xffefb0,amount));
}
void skyLayer(Canvas c,const Scene &s,const Sky &sky) {
  const Light &p=sky.p;
  int mid=c.w/2;
  float t=s.time;
  int sx=mid+sky.sunX,sy=sky.sunY;
  Crescent disk(mid,s);
  // Three pixel-stepped bands of light behind the sun. Drawing scan lines
  // keeps this inexpensive even on the microcontroller's RGB565 canvas.
  for(int y=0;y<240;y+=4){
    Color base=sky.gradient(y);
    c.box(0,y,c.w,4,base);
    if(sky.warmth<.02f)continue;
    int offset=y+2-sy;
    for(int i=0;i<3;i++){
      int r=68-i*17;
      if(offset<=-r||offset>=r)continue;
      int half=4*roundPx(sqrtf(float(r*r-offset*offset))*.25f);
      Color glow=blend(base,0xffe699,sky.warmth*(.13f+.16f*i));
      c.box(sx-half,y,2*half,4,glow);
    }
  }
  if(sky.daylight<1)for(int i=0;i<c.w/7;i++){
    auto h=randAt(i+23);
    int x=h%c.w,y=(h>>12)%127;
    if(c.w>240 && y<53 && (x<90||x>c.w-85))continue;
    if((x-disk.x)*(x-disk.x)+(y-disk.y)*(y-disk.y)<(disk.r+7)*(disk.r+7))continue;
    float a=wave(i+t*(1+i%3*.36f));
    Color star=blend(sky.gradient(y),cream,(.5f+a*.5f)*(1-sky.daylight)*(1-sky.cloudCover));
    if(i%5==0)c.sparkle(x,y,2+roundPx(3*a),star);
    else c.box(x,y,2,2,star);
  }
  if(sky.distance>-25 && s.weather<=Cloudy) sun(c,sx,sy,t,sky);
  int n=s.weather==Clear?2:s.weather==Fair?3:s.weather==Mist?4:7;
  for(int i=0;i<n;i++){
    int x=roundPx(cycle(c.w*.5f+(i==0?-85:i==1?116:i*91-124)+65+t*(2+i%3+s.wind*.16f),c.w+130))-65;
    int y=i==0?65:i==1?94:i==2?46:18+(i*29)%52;
    if(i==0 && s.weather<=Fair)y+=roundPx(35*sky.daylight*(1-ease(.25f,.50f,sky.day)));
    cloud(c,x,y,i<=1?(i==0?2:1):3,p);
  }
  moon(c,s,sky);
  if(s.weather==Storm && cycle(t,9)<.58f) {
    int x=mid+(int(t/9)%2?66:-66);
    for(int j=0;j<8;j++)c.box(x-j*2,42+4*j,15,4,0xffec9c);
    for(int j=0;j<9;j++)c.box(x+2-j*2,70+4*j,19-j*2,4,0xffec9c);
  }
}

void daisy(Canvas c,int x,int y,int size,Color petals,Color center) {
  int r=size;
  c.box(x-r,y-r*3,2*r,6*r,petals);
  c.box(x-3*r,y-r,6*r,2*r,petals);
  c.box(x-r,y-r,r*2,r*2,center);
}
float breathCycle(float age);

// The feet use world coordinates. Each stance is planted between two contacts.
// A route has a short look, a walk across the garden and a return to the nest.
struct Trail {
  float x=0,depth=0,turn=0,step=0,swing=0,roll=0,landing=0;
  float toes[2]={-30,30},soleY[2]={211,211},lift[2]={0,0};
  int side=1;
  float distanceAt(float u,int count) const {
    // Ease just the first and last step. Keep a uniform pace between them.
    u=clip(u/count)*count;
    if(u<1)return u*u*.5f;
    if(u>count-1)return count-1-.5f*(count-u)*(count-u);
    return u-.5f;
  }
  float lane(float offset)const{
    float d=offset/36;
    return d*d*(offset*side>0?1:.68f);
  }
  float stride(float x0,float x1,float u,int count)const{
    return x0+(x1-x0)*distanceAt(u,count)/(count-1);
  }
  void leg(float t,float x0,float x1,int count,float pace) {
    float u=t/pace;
    float facing=x1>x0?1:-1;
    turn=facing*ease(-.58f,-.10f,t)*(1-ease(count*pace+.34f,count*pace+.95f,t));
    x=stride(x0,x1,u,count);
    depth=lane(x);
    float moving=ease(-.1f,.55f,u)*(1-ease(count-.44f,count+.08f,u));
    step=moving;
    float phase=cycle(u,1);
    int k=int(floorf(u));
    int foot=(k+(facing>0?1:0))&1;
    swing=moving*sinf(phase*pi);
    roll=(foot==0?1:-1)*swing;
    landing=moving*curve(-.18f,.04f,.29f,cycle(u+.2f,1)-.2f);
    for(int i=0;i<2;i++) {
      float a=k+.5f,b=a,q=0;
      if(i==foot) {
        a=k-.5f;b=k+1.5f;
        q=ease(.03f,.92f,phase);
        lift[i]=swing*7;
      }
      float px=stride(x0,x1,a,count),nx=stride(x0,x1,b,count);
      float center=px+(nx-px)*q,d=lane(px)+(lane(nx)-lane(px))*q;
      float stance=(i==0?-30.f:30.f)*(1-.14f*d);
      toes[i]=center+stance;
      soleY[i]=211-13*d;
    }
  }
  explicit Trail(float time) {
    float t=cycle(time,40);
    side=cycle(time,80)<40?1:-1;
    if(t<8)leg(t-4,0,side*36,5,.355f);
    else if(t<13)leg(t-8.75f,side*36,-side*36,9,.305f);
    else leg(t-14,-side*36,0,5,.385f);
  }
};

float activityBlend(const Scene &s) {
  if(!s.activity || s.thirsty || s.action!=Idle)return 0;
  return clip(s.activityAmount)*(1-s.signAmount)*(1-s.timerAmount)*(1-s.dialAmount);
}
// Leaf has just two legs. Keep both feet planted through a weighted squat.
float squat(float t) {
  float f=cycle(t,4.4f);
  return ease(.24f,1.45f,f)*(1-ease(1.76f,2.75f,f));
}
float sip(float t) {
  float f=cycle(t,5.1f);
  return ease(.65f,1.6f,f)*(1-ease(2.5f,3.35f,f));
}

// The eyes, body and props use the same landmarks in each action.
float taskDone(float t) {return curve(3.4f,4.15f,5.25f,cycle(t,6));}
float bite(float t) {
  float f=cycle(t,4);
  return ease(.12f,.82f,f)*(1-ease(.96f,1.82f,f));
}
float chew(float t) {
  float f=cycle(t,4);
  return curve(2.04f,2.48f,3.65f,f)*wave((f-2.2f)*17);
}
float readAcross(float t) {
  float page=cycle(t,6),line=cycle(page,1.5f);
  if(page>=4.5f)return 1-ease(4.65f,5.85f,page);
  return ease(.04f,1.2f,line)*(page>=3 ? 1:1-ease(1.28f,1.47f,line));
}

struct Pose {
  int cx,ground,shadeX,shadeY;
  int toe[2],sole[2];
  float lift[2];
  float sx,sy,lean,tilt,flutter,sleep,joy,surprise;
  float gaze,turn,roll,step,depth,hop,breathing,sleepAge,scale;
  Pose(const Scene &s,int mid) {
    float t=s.time,a=s.age;
    float gust=(s.action==Wind?1.f:0.f)*ease(0,.45f,a)*(1-ease(3.6f,5,a));
    float shake=curve(0,.45f,1.85f,cycle(t+8,14));
    bool rain=s.weather==Rain||s.weather==Storm;
    float shiver=(s.weather==Snow||rain)?curve(0,.75f,1.5f,cycle(t+5,12)):0;
    bool dark=s.minute<s.rise-25||s.minute>s.set+25;
    float rest=cycle(t,40);
    float bedtime=dark?19:23, wake=dark?36:30;
    sleepAge=s.action==Nap?a:rest-bedtime;
    sleep=s.action==Nap?ease(0,1.2f,a):0;
    if(s.action==Idle && s.phase==Off)
      sleep=ease(bedtime,bedtime+1.6f,rest)*(1-ease(wake,wake+1.5f,rest));
    if(s.weather==Storm)sleep*=ease(.3f,2.8f,cycle(t,9));
    sleep*=1-s.signAmount;
    float excited=(s.action==Love||s.action==Celebrate)?1:0;
    joy=excited*ease(0,.22f,a)*(1-ease(2.6f,3.4f,a));
    if(s.action==Water)joy=curve(1,2,4.7f,a);
    hop=excited*(curve(0,.35f,.72f,a)+.58f*curve(.72f,1,1.34f,a));
    if(s.action==Celebrate)hop+=curve(1.4f,1.7f,2.1f,a);
    float stretch=0;
    if(s.action==Idle && s.phase==Off && !s.signAmount){
      if(skyMorning(s)) {
        float morning=cycle(t,20);
        stretch=curve(0,1.4f,2.9f,morning);
        hop+=curve(2.6f,3,3.45f,morning);
        joy=curve(.35f,2,4,morning);
      }else if(s.minute>s.set-42 && s.minute<s.set+18) {
        sleep=clip(sleep+curve(.2f,2,3.2f,rest)*.69f);
      }else if(!dark && s.weather==Clear) {
        joy=curve(0,1.4f,3.4f,cycle(t+2,16));
      }else if(s.weather==Mist) {
        stretch=curve(0,.9f,1.9f,cycle(t,7));
      }
    }
    surprise=shiver+(s.weather==Storm?1-ease(.35f,1,cycle(t,9)):0);
    // While a nap is requested, finish lowering the raised foot in place.
    Trail trail(s.action==Nap?t-a+.17f*ease(0,.36f,a):t);
    float task=activityBlend(s);
    if(task>0){
      bool asleep=s.activity==Sleeping;
      if(asleep)sleepAge=t;
      sleep+=(float(asleep)-sleep)*task;
      hop*=1-task;
      stretch*=1-task;
      surprise*=1-task;
      float delight=0;
      if(s.activity==CoffeeBreak)delight=sip(t);
      if(s.activity==Eating)delight=curve(2.15f,2.65f,3.6f,cycle(t,4));
      if(s.activity==AtWork)delight=taskDone(t);
      if(s.activity==Lifting)delight=curve(2.55f,3.05f,3.8f,cycle(t,4.4f));
      joy+=(delight-joy)*task;
      shiver*=1-task;
      if(s.activity==OutWalking) {
        // Step out for a real walk instead of pausing for the garden visitor.
        float lane=cycle(t,7.8f);
        trail.side=1;
        if(lane<3.9f)trail.leg(lane-.42f,-30,30,9,.31f);
        else trail.leg(lane-4.32f,30,-30,9,.31f);
      }
    }
    float active=1-sleep;
    float travel=(1-s.timerAmount)*(1-s.signAmount);
    if(s.activity!=OutWalking)travel*=1-task;
    depth=trail.depth*travel;
    step=trail.step*active*travel;
    roll=trail.roll*active*travel;
    turn=trail.turn*active*travel;
    float strideUp=trail.swing*active*travel;
    float compression=trail.landing*active*travel;
    scale=(1-.14f*depth)*(1-.46f*s.timerAmount)*(1-.32f*s.signAmount);
    float quiet=1-.65f*s.timerAmount;
    float quietBreath=sinf(t*2.48f);
    breathing=curve(0,.96f,2.6f,cycle(sleepAge,4.2f));
    float breath=quietBreath*active+sleep*(2*breathing-1);
    float squash=curve(.56f,.73f,.9f,a)*excited;
    sx=scale*(1+.055f*sleep-.012f*breath+.055f*squash-.045f*hop+.022f*compression);
    sy=scale*(1-.205f*sleep+.024f*breath-.1f*squash+.05f*hop+.068f*stretch
              -.034f*compression+.008f*strideUp);
    if(task>0){
      if(s.activity==Lifting) {
        float depth=squat(t);
        sy+=task*(.04f*curve(2.48f,2.75f,3.22f,cycle(t,4.4f))-.26f*depth);
        sx+=task*.09f*depth;
      }
      if(s.activity==Meditating)sy+=task*(breathCycle(t)-.5f)*.12f;
      if(s.activity==AtWork||s.activity==Reading)sy-=task*(.022f+.014f*wave(t*4));
      if(s.activity==AtWork)sy+=task*.06f*taskDone(t);
      if(s.activity==Eating){
        sx+=task*.032f*chew(t);
        sy-=task*(.31f*bite(t)+.028f*chew(t));
      }
      if(s.activity==CoffeeBreak)sy-=task*.13f*sip(t);
    }
    float walkX=travel*trail.x;
    float bias=active*(shiver*2*sinf(t*38)+gust*4);
    shadeX=mid+roundPx(walkX);
    shadeY=211-roundPx(13*depth+15*s.timerAmount-4*s.signAmount);
    float position=task*(s.activity==Painting?-22:s.activity==Cooking?-9:0);
    shadeX+=roundPx(position);
    shadeY-=roundPx(task*(s.activity==Sleeping?5:s.activity==Meditating?9:s.activity==OutWalking?0:3));
    cx=mid+roundPx(walkX+position+bias+roll*2.1f+turn*1.7f);
    float height=active*hop*20+strideUp*5+step*2;
    ground=shadeY-roundPx(height);
    for(int i=0;i<2;i++){
      lift[i]=trail.lift[i]*active*travel;
      float localFoot=trail.toes[i]-trail.x;
      // Make room for the bowl between the same two planted feet.
      float stance=30+(s.activity==Eating?7*task:0);
      float anchor=(i==0?-stance:stance)*scale;
      toe[i]=mid+roundPx(walkX+position+anchor+travel*active*(localFoot-(i==0?-30:30)*(1-.14f*trail.depth)));
      sole[i]=shadeY-roundPx(lift[i]+hop*20*active+(211-13*trail.depth-trail.soleY[i])*active*travel);
    }
    float look=curve(1,2,3.8f,cycle(t,10))*sinf(t*.79f);
    if(s.weather==Mist)look=sinf(t*2);
    gaze=turn*4+look*(1-fabsf(turn))*.85f;
    float lag=step*sinf(t*8-.4f);
    lean=active*(sinf(t*1.55f)*.55f+gust*2.8f+shake*sinf(t*17)*1.8f)*quiet+roll*.6f-turn*1.15f;
    float breeze=clip(s.wind/27.f);
    tilt=quiet*active*(sinf(t*2)*.052f+gust*.36f+breeze*.14f+shake*sinf(t*18)*.25f)
         +turn*.065f+roll*.068f;
    flutter=sinf(t*2.5f)*.04f+active*(sinf(t*10)*(.012f+breeze*.06f+gust*.12f)+joy*.22f)
              -.30f*sleep+.07f*sleep*breathing+.07f*lag-.08f*compression;
    if(rain)flutter+=.36f*curve(0,.25f,.78f,cycle(t,5))-.10f;
    if(s.weather==Cloudy||s.weather==Fair)tilt+=.094f*sinf(t*1.8f);
    if(s.action==Water)flutter+=.16f*sinf(a*10);
    flutter*=quiet;
    if(task>0) {
      if(s.activity!=OutWalking){
        float lookAt=s.activity==AtWork?1.1f+.68f*sinf(t*3)+1.5f*taskDone(t):
          s.activity==Reading?2.8f*readAcross(t)-1.4f:
          s.activity==Eating?1.1f*(1-ease(.1f,.75f,cycle(t,4))+ease(3.48f,4,cycle(t,4))):
          s.activity==Cooking?2.2f:s.activity==Painting?2.9f:0;
        gaze+=(lookAt-gaze)*task;
        tilt+=task*(s.activity==Painting?.11f:s.activity==Lifting?.055f*sinf(t*5):0);
        flutter+=task*(s.activity==Lifting?-.14f*squat(t):s.activity==Meditating?.17f*breathCycle(t)-.14f:0);
      }
    }
    if(s.action==Breathe || s.action==Garden || s.thirsty) {
      float expansion=breathCycle(s.age);
      bool breath=s.action==Breathe&&!s.thirsty;
      float settle=s.thirsty?1:ease(0,.5f,s.age);
      float target=s.thirsty?.67f:breath?.54f+expansion*.19f:.58f;
      if(s.signAmount>0)target-=.09f*s.signAmount;
      scale+=(target-scale)*settle;
      sx+=(target-sx)*settle;
      sy+=(target*(1+.018f*sinf(t*2))-sy)*settle;
      int x=mid;
      int y=s.thirsty?215:breath?157+roundPx(14*expansion):150;
      cx=shadeX=roundPx(cx+(x-cx)*settle);
      ground=shadeY=roundPx(ground+(y-ground)*settle);
      if(breath)ground-=roundPx(4*expansion);
      turn=step=hop=roll=surprise=sleep=0;
      gaze=0;
      joy=s.thirsty?.1f:breath?0:.82f;
      lean=.35f*sinf(t*2);
      flutter=breath?-.15f+.23f*expansion:.04f*sinf(t*3);
      tilt=.03f*sinf(t*2);
      for(int i=0;i<2;i++){
        toe[i]=cx+roundPx((i?30:-30)*target);sole[i]=ground;lift[i]=0;
      }
    }
    if(s.action==BreakTime) {
      // Each jump has a short crouch, a ballistic arc and a soft landing.
      float beat=cycle(a,1.f);
      float flight=clip((beat-.14f)/.58f);
      hop=4*flight*(1-flight);
      float bend=curve(0,.09f,.17f,beat)+curve(.68f,.78f,.97f,beat);
      scale=.68f;
      sx=scale*(1+.085f*bend-.04f*hop);
      sy=scale*(1-.13f*bend+.045f*hop);
      cx=shadeX=mid;shadeY=218;ground=shadeY-roundPx(23*hop);
      turn=step=roll=surprise=sleep=gaze=lean=0;
      joy=.22f+.78f*hop;
      tilt=.055f*sinf(a*pi);
      flutter=.13f*sinf(beat*2*pi-.9f);
      for(int i=0;i<2;i++){
        toe[i]=cx+(i?1:-1)*roundPx(20+4*hop);sole[i]=ground;lift[i]=0;
      }
    }
    if(s.action==Thanks && !s.thirsty)joy=curve(0,.33f,3.1f,a);
  }
  static bool skyMorning(const Scene &s) {
    return s.minute>s.rise-20 && s.minute<s.rise+35;
  }
  int x(float u)const{return cx+roundPx(u*sx*3);}
  int y(float v)const{return ground+roundPx(v*sy*3);}
  void rect(Canvas c,float u,float v,float w,float h,Color col)const{
    c.box(x(u),y(v),x(u+w)-x(u),y(v+h)-y(v),col);
  }
};
// One tree, with a fixed set of forks under the four seasonal crowns.
void parkTree(Canvas c,const Scene &s,const Sky &sky,int shift) {
  const auto season=seasonAt(s.day);
  const bool snow=s.weather==Snow;
  const bool winter=season==Winter,fall=season==Autumn,spring=season==Spring;
  const int x=c.w/2+90-2*shift,y=188;
  const float t=s.time;
  float gust=clip(s.wind/28.f)+(s.action==Wind?curve(0,1,5,s.age):0);
  float sway=(.55f+2*gust)*sinf(t*1.7f)+gust*sinf(4.1f*t);
  auto tint=[&](Color base){
    base=blend(base,sky.p.city,.12f+sky.cloudCover*.25f);
    return blend(base,sky.p.city,.51f*(1-sky.daylight));
  };
  Color wood=tint(winter?0x805b61:0x8b5e44);
  Color bark=tint(winter?0xab7d73:0xcc9155);
  Color frost=tint(0xfffefa);
  struct Twig {int8_t x0,y0,x1,y1,w;};
  static const Twig branches[]={
    {0,0,-2,16,10},{-2,16,0,34,8},{0,34,-4,52,7},{-4,52,0,73,5},
    {0,73,-6,90,3},{0,73,12,83,3},{12,83,13,93,2},{12,83,22,85,2},
    {-3,54,-19,69,4},{-19,69,-20,82,3},{-19,69,-30,74,2},
    {-2,44,16,58,5},{16,58,20,75,3},{16,58,29,64,3},{29,64,31,71,2},
    {0,31,-15,44,5},{-15,44,-25,46,4},{-25,46,-32,54,3},
    {-15,44,-18,57,3},{-18,57,-27,62,2},{-18,57,-17,63,2},
    {0,26,16,36,5},{16,36,25,46,3},{16,36,28,38,2}
  };
  for(auto b:branches) {
    int n=high(high(b.x1-b.x0,b.x0-b.x1),b.y1-b.y0);
    for(int i=0;i<=n;i+=2){
      int h=b.y0+(b.y1-b.y0)*i/n;
      int px=x+b.x0+(b.x1-b.x0)*i/n+roundPx(h*h*sway/8100)-b.w/2;
      int py=y-h;
      c.box(px,py,b.w,b.w,wood);
      if(b.w>=4)c.box(px,py,b.w/2,b.w,bark);
      if(snow && h>32 && n>b.y1-b.y0)c.box(px,py-2,b.w,3,frost);
    }
  }
  // Leave the winter silhouette open. A tiny red cardinal perches in the fork.
  if(winter) {
    int bx=x-20+roundPx(.25f*sway),by=y-47;
    float perch=cycle(t,11);
    int bob=roundPx(2*curve(1,1.2f,1.5f,perch));
    Color wing=tint(0x90343a),red=blend(0xff5250,0xd33f58,1-sky.daylight);
    c.box(bx+3,by-3,7,3,wing);
    c.box(bx+7,by,5,2,wing);
    c.panel(bx-5,by-9+bob,12,9-bob,red,2);
    c.box(bx,by-6+bob,6,4,wing);
    c.box(bx-5,by-12+bob,7,7,red);
    c.box(bx-1,by-14+bob,3,3,red);
    c.box(bx-7,by-9+bob,3,2,0xffc165);
    if(perch<3||perch>3.16f)c.box(bx-4,by-10+bob,2,2,0x291d24);
    return;
  }
  Color deep=spring?0xc96b89:fall?0xb85336:0x38875d;
  Color middle=spring?0xf3a5b7:fall?0xec8035:0x64b966;
  Color light=spring?0xffcfda:fall?0xffba48:0x9ad75d;
  Color tip=spring?0xfff8e3:fall?0xffe578:0xcce965;
  if(fall){
    float late=ease(278,324,s.day);
    middle=blend(middle,0xd94d32,late);
    light=blend(light,0xf88939,late);
  }else if(spring){
    float late=ease(109,150,s.day);
    deep=blend(deep,0x539d70,late);
    middle=blend(middle,0xa7d17e,late);
    light=blend(light,0xe0ed9f,late);
  }
  deep=tint(deep);middle=tint(middle);light=tint(light);tip=tint(tip);
  struct Bough {int8_t dx,h,r;};
  static const Bough crown[]={
    {-23,54,14},{-4,59,19},{18,50,16},{26,65,12},{-20,70,14},
    {11,75,18},{-5,84,15},{-14,64,12},{6,63,14}
  };
  for(int i=0;i<9;i++) {
    auto b=crown[i];
    int u=x+b.dx+roundPx(sway*b.h/82+.66f*sinf(t*2+i)),v=y-b.h;
    int r=b.r-(spring?2:0);
    if(fall&&s.day>311)r-=roundPx(8*ease(311,334,s.day));
    c.oval(u,v,r+1,r,deep);
    c.oval(u-1,v-3,r-1,r-2,middle);
    c.oval(u-3,v-r/2,r-4,r/2,light);
    c.box(u-r+3,v-r/2,5,3,light);
    c.box(u-2,v-r+2,6,3,tip);
    if(spring)daisy(c,u-4,v-2,1,tip,0xffc169);
    if(snow)c.oval(u-1,v-r+1,r-4,4,frost);
  }
  // A sparse shower stays behind Leaf, away from the timer and the clock.
  if((spring||fall)&&!snow){
    for(int i=0;i<4;i++){
      float u=cycle(t*(.105f+.016f*i)+i*.31f,1);
      int px=x-19+10*i+roundPx(10*sinf(10*u+i)-u*(25+55*gust));
      int py=y-67+roundPx(83*u);
      if(py>y-5)continue;
      int size=2+roundPx(2*wave(t*5+i));
      c.box(px,py,size,3,spring?tip:light);
      c.box(px-1,py+2,3,2,middle);
    }
  }
}


// The far skyline, park and foreground each move a few different pixels.
// This keeps the feet readable against a quieter strip of grass.
void landscape(Canvas c,const Scene &s,const Sky &sky,const Pose &p) {
  auto &pal=sky.p;
  int mid=c.w/2;
  float t=s.time;
  int shift=roundPx((p.shadeX-mid)*.075f);
  Color far=blend(pal.city,pal.bottom,.50f);
  Color near=blend(pal.city,pal.bottom,.10f);
  for(int i=-13;i<=13;i++){
    auto h=randAt(i+72);
    int x=mid+16*i-shift,y=125+h%39;
    c.box(x,y,16,64,far);
    c.box(x+4,y-4,9,6,far);
  }
  // Rooftops and water tanks, slightly darker than the distant towers.
  for(int i=-11;i<=11;i++) {
    auto h=randAt(i+17);
    int x=mid+i*18-shift,y=143+h%34;
    if(x<-26||x>=c.w)continue;
    Color wall=blend(near,pal.bottom,i%2?.10f:0);
    if(i==-5 || i==8) {
      y=130;
      c.box(x+3,y-12,14,12,wall);
      c.box(x+6,y-18,8,8,wall);
      c.box(x+9,y-31,2,16,wall);
      c.box(x+8,y-33,4,4,blend(0xffb392,wall,ease(.20f,.72f,sky.daylight)));
      for(int dx=6;dx<16;dx+=4)c.box(x+dx,y-8,2,27,blend(wall,pal.cloud,.28f));
    }else if(i==5 || i==-8) {
      y=153;
      c.box(x+3,y-9,2,9,wall);c.box(x+13,y-9,2,9,wall);
      c.box(x+2,y-19,14,12,wall);
      c.box(x+4,y-16,3,7,blend(wall,pal.cloud,.38f));
      for(int j=0;j<4;j++)c.box(x+j*2,y-19-j*2,18-4*j,2,wall);
    }
    c.box(x,y,20,58,wall);
    c.box(x,y,3,52,blend(wall,far,.57f));
    for(int j=0;j<6;j++)for(int k=0;k<3;k++)if((h>>(j*3+k))&1){
      float threshold=.1f+.68f*float((h>>(j+k))&7)/7;
      Color glass=blend(wall,pal.bottom,.6f);
      Color bulb=(h>>(j+2*k))&4?0xffda8e:0xfff1bd;
      c.box(x+4+5*k,y+5+7*j,3,4,blend(bulb,glass,ease(threshold,threshold+.21f,sky.daylight)));
    }
  }
  if(s.weather==Mist)for(int i=0;i<7;i++)
    c.panel(roundPx(cycle(t*7+i*79,c.w+130))-130,87+i*13,130,6,blend(pal.cloud,pal.bottom,.45f),1);
  bool snow=s.weather==Snow;
  Color grass=snow?blend(pal.cloud,0xffffff,.75f):pal.hill;
  Color midtone=snow?blend(grass,pal.shade,.40f):blend(grass,pal.grass,.48f);
  // Shrubs in front of the city, with a stepped, sunlit edge.
  for(int i=-12;i<=12;i++){
    int x=mid+i*16-2*shift;
    int y=180+roundPx(6*sinf(i*.84f))-randAt(i+11)%13;
    c.oval(x,y,18,14,blend(pal.farHill,pal.bottom,.20f));
    c.oval(x,y+4,18,14,pal.farHill);
    c.box(x-18,y+4,36,27,pal.farHill);
  }
  parkTree(c,s,sky,shift);
  for(int x=0;x<c.w;x+=4) {
    int dx=x-mid+shift;
    int h=188-roundPx(dx*dx*.0004f+3*sinf(dx*.042f));
    c.box(x,h,4,240-h,grass);
    c.box(x,h,4,3,snow?0xf9ffff:blend(pal.hill,cream,.16f+.16f*sky.daylight));
    int front=228-roundPx(dx*dx*.00085f+3*sinf(dx*.062f));
    c.box(x,front,4,240-front,midtone);
  }
  for(int i=0;i<54;i++){
    unsigned h=randAt(i+42);
    int x=mid+int(h%392)-196-shift*2,y=192+(h>>13)%46;
    if(y<224)c.box(x,y,4+i%6,2,midtone);
    else if(!snow) {
      c.box(x,y,3,4,pal.grass);c.box(x+3,y-2,3,4,pal.grass);
    }
  }
  if(snow||seasonAt(s.day)==Winter)return;
  // Daisies vary in size and sway with the air.
  for(int i=-6;i<=6;i++) {
    if(i>-3&&i<3)continue;
    int x=mid+24*i-3*shift,y=199+(i*7)%14-(i*i/4);
    c.box(x-1,y,3,10,pal.grass);
    c.box(x+1,y+5,5,3,pal.grass);
    int dx=roundPx((1.2f+.035f*s.wind)*sinf(t*2+i));
    daisy(c,x+dx,y,i%3?2:1,blend(0xb5d8bb,i%2?0xffadb5:0xfffee0,.56f+.44f*sky.daylight),0xffbc65);
  }
}

void visit(Canvas c,const Scene &s,const Pose &p,const Sky &sky) {
  float t=cycle(s.time,40);
  if(t<2||t>17||p.sleep>.1f||s.timerAmount>0||s.signAmount>0||
     activityBlend(s)>.1f||s.action!=Idle||s.weather>=Rain||s.weather==Mist)return;
  // Leaf watches a visitor cross to the far edge and follows it home.
  float side=cycle(s.time,80)<40?1:-1;
  float path=59*ease(2,5,t)-137*ease(6.5f,10,t)+181*ease(13,17,t);
  int x=c.w/2+roundPx(side*(path+12+7*sinf(t*3)));
  int y=roundPx(36+54*ease(2.8f,5,t)-57*curve(6.4f,8.9f,10.8f,t)
                -68*ease(12.8f,16.7f,t)+8*sinf(t*4));
  float size=ease(2,2.7f,t)*(1-ease(15.7f,17,t));
  if(size<.3f)return;
  int a=roundPx(size*5);
  if(sky.daylight<.48f){
    // Follow a lower arc near the moon instead of crossing its bright edge.
    Crescent disk(c.w/2,s);
    float route=1-ease(23,53,fabsf(float(x-disk.x)));
    y+=roundPx(high(0,disk.y+disk.r+10-y)*route);
    c.sparkle(x,y,a,0xffed97);
    c.box(x-2,y-2,4,4,cream);
  }else{
    int w=1+roundPx(a*wave(32*t));
    for(int sign=-1;sign<=1;sign+=2){
      c.box(x+(sign==1?1:-w-1),y-6,w,7,0xf78f6e);
      c.box(x+(sign==1?1:-w),y-5,w-1,4,0xffdb8c);
      c.box(x+(sign==1?1:-4),y+1,3,3,0xffb185);
    }
    c.box(x-1,y-3,2,7,0x735543);
  }
}

// Each blade bends progressively to its tip. The stem and the inside tips
// share the same two joints, including on the short side of a turn.
float bladeFlex(const Pose &p,bool left,int i,int count) {
  return i*((left?-p.tilt:p.tilt)-p.flutter*(.3f+.7f*i/count));
}
void blade(Canvas c,const Pose &p,bool left,Color color,float light) {
  static const int8_t leftTop[]={-44,-45,-46,-47,-48,-48,-49,-49,-49,-49,-49,-49,-48,-48,-48,-47,-47,-46,-46,-45,-44,-43,-42,-41,-39,-38,-36};
  static const int8_t leftEdge[]={-44,-43,-42,-41,-40,-40,-39,-39,-38,-38,-38,-37,-37,-37,-37,-37,-36,-36,-36,-36,-35,-35,-35,-34,-34,-34,-33};
  static const int8_t rightTop[]={-38,-39,-40,-41,-42,-43,-43,-43,-44,-44,-44,-44,-44,-44,-44,-45,-45,-45,-45,-45,-45,-45,-44,-44,-44};
  static const int8_t rightEdge[]={-38,-37,-37,-37,-36,-36,-36,-36,-36,-36,-36,-36,-36,-36,-36,-36,-36,-37,-37,-38,-38,-39,-40,-41,-43};
  int count=left?27:25;
  float joint=p.lean*(left?1:.56f);
  float span=1-.10f*fabsf(p.turn)+(left?.06f:-.06f)*p.turn;
  Color shade=blend(color,0x419a60,.29f);
  Color edge=blend(color,0xfffec4,.25f+.31f*light);
  for(int pass=0;pass<2;pass++)for(int i=0;i<count;i++){
    int top=left?leftTop[i]:rightTop[i];
    int bottom=left?leftEdge[i]:rightEdge[i];
    float x=joint+span*(left?-i-1:i);
    int dy=roundPx(bladeFlex(p,left,i,count));
    int len=bottom-top+1;
    float v=top+dy;
    if(!pass){p.rect(c,x-1,v-1,span+2,len+2,ink);continue;}
    p.rect(c,x,v,span,len,color);
    if(len>3)p.rect(c,x,v+len-2,span,2,shade);
    if(len>6 && i>3 && i<count-4)p.rect(c,x,v,span,1,edge);
    if(len>8 && i<11)p.rect(c,x,v+len-3,span,1,shade);
  }
}

void feet(Canvas c,const Pose &p,Color body) {
  for(int i=0;i<2;i++) {
    int x=p.toe[i],y=p.sole[i];
    int r=roundPx(9*p.scale+p.lift[i]*.28f);
    int edge=high(2,roundPx(3*p.scale));
    int top=low(p.ground-roundPx(23*p.scale),y-3*edge);
    int kick=roundPx(p.lift[i]*p.turn*.68f);
    Color sole=blend(body,0x399f65,.44f);
    c.box(x-r,top,r*2,y-top-edge,ink);
    c.box(x-r+edge,y-edge,r*2-edge*2,edge,ink);
    c.box(x-r+edge,top+edge,r*2-edge*2,y-top-edge*3,sole);
    c.box(x-r+edge*2,y-2*edge,r*2-edge*4,edge,body);
    if(kick) {
      int side=kick<0?x-r+kick:x;
      c.box(side,y-edge*3,r+high(kick,-kick),edge*2,ink);
      c.box(side+edge,y-edge*3,r+high(kick,-kick)-edge*2,edge,body);
    }
  }
}

void bodyLayers(Canvas c,const Pose &p,Color body,const Sky &sky) {
  static const int8_t widths[]={6,9,12,14,15,16,17,18,19,19,20,20,21,21,21,22,22,22,22,22,22,21,20,19,18,16,14,12,8};
  constexpr int n=sizeof(widths);
  Color shadow=blend(body,0x24935d,.43f);
  Color half=blend(body,shadow,.56f);
  Color reflection=blend(0x98efed,0xe3ffad,sky.daylight);
  Color rim=blend(body,blend(reflection,0xffdda4,sky.warmth),.52f);
  Color shine=blend(rim,0xffffe5,.45f);
  for(int j=0;j<n;j++) {
    int r=widths[j];
    int inside=j==0||j==n-1?0:low(low(r-1,widths[j-1]),widths[j+1]);
    float offset=(p.turn*.95f+p.roll*.58f)*(1-j/27.f);
    int v=j-32;
    p.rect(c,offset-r,v,r*2,1,ink);
    if(!inside)continue;
    float left=offset-inside;
    p.rect(c,left,v,2*inside,1,shadow);
    int halfWidth=j>24?0:low(inside*2,2*inside-high(0,(j-9)/4));
    int litWidth=j>22?0:low(inside*2,2*inside-high(0,(j-5)/3));
    if(j>=21)litWidth=low(litWidth,(23-j)*12);
    if(j>=23)halfWidth=low(halfWidth,(25-j)*12);
    int border=high(0,(j-17)/3);
    if(halfWidth>border)p.rect(c,left+border,v,halfWidth-border,1,half);
    if(litWidth>border)p.rect(c,left+border,v,litWidth-border,1,body);
    if(j>=2&&j<=11){
      p.rect(c,left,v,j<8?2:1,1,blend(rim,body,sky.evening?sky.warmth*.5f:0));
      if(sky.evening&&sky.warmth>.01f)
        p.rect(c,offset+inside-1,v,1,1,blend(body,rim,sky.warmth));
    }
    if(j==1)p.rect(c,left,v,2*inside,1,rim);
  }
  p.rect(c,-11+p.turn,-26,3,1.25f,shine);
  p.rect(c,-12+p.turn,-25,2,1.25f,shine);
  p.rect(c,-14+p.turn,-23,1.2f,1.2f,rim);
}

// Let the exhale lift a little bubble out of the mouth. On release the
// bubble follows its own path, then breaks into droplets and glints.
struct Bubble {
  float u,dx,dy,r,pop;
  explicit Bubble(const Pose &p) {
    u=cycle(p.sleepAge,4.2f);
    float inflate=ease(.97f,2.48f,u);
    float release=ease(1.84f,3.77f,u);
    float sway=sinf(release*pi*2);
    float direction=cycle(p.sleepAge,8.4f)<4.2f?1:-1;
    float size=clip((p.sleep-.55f)*2.25f);
    pop=clip((u-3.6f)/.44f);
    r=(15*inflate+2.0f*release+3.5f*ease(3.42f,3.62f,u))*size;
    dx=direction*(17*inflate+37*release+7*sway)*size;
    dy=-(8*inflate+91*release)*size;
  }
};

void sleepBubble(Canvas c,const Pose &p,int mouthX,int mouthY) {
  Bubble b(p);
  if(b.r<1.65f)return;
  int x=mouthX+roundPx(b.dx*p.scale),y=mouthY+roundPx(b.dy*p.scale);
  if(b.pop>0){
    for(int i=0;i<7;i++){
      float a=i*(2*pi/7)+.45f;
      float d=16+14*ease(0,1,b.pop);
      int dx=roundPx(sinf(a)*d),dy=roundPx(sinf(a+pi/2)*d+7*b.pop*b.pop);
      int rad=roundPx(3*(1-b.pop));
      if(rad>0)c.sparkle(x+dx,y+dy,rad,i%2?0xb5f4ff:0xfffbdc);
    }
    return;
  }
  int r=high(2,roundPx(b.r*p.scale));
  // Translucent centre sampled from the already drawn sprite and sky.
  for(int j=-r;j<r;j+=2) {
    int h=roundPx(sqrtf(float(r*r-(j+1)*(j+1))));
    for(int i=-h;i<h;i+=2) {
      int px=x+i,py=y+j;
      if(px<0||px>=c.w||py<0||py>=240)continue;
      uint16_t pixel=c.data[py*c.w+px];
      Color bg=((pixel&0xf800)<<8)|((pixel&0x7e0)<<5)|((pixel&31)<<3);
      Color col=blend(bg,0x98eaf9,.44f);
      int d=i*i+(j+1)*(j+1);
      if(d>(r-2)*(r-2))col=j<0?0xf5ffff:0xaaf4ff;
      else if(d>(r-4)*(r-4)&&j>1)col=0x79cce4;
      c.box(px,py,2,2,col);
    }
  }
  if(r>=6) {
    c.box(x-r/2,y-r/2,high(2,r/3),3,0xffffff);
    c.box(x-r/2-2,y-r/2+2,3,high(2,r/4),0xffffff);
    if(r>=11)c.box(x+r/3,y+r/3,3,3,0xfffee5);
  }
}

void character(Canvas c,const Scene &s,const Pose &p,const Sky &sky) {
  Color body=blend(pet,0x5cb890,(1-sky.daylight)*.6f);
  Color leaf=blend(shoot,0x77d6a7,(1-sky.daylight)*.6f);
  body=blend(body,0xd9b878,.15f*sky.warmth);
  leaf=blend(leaf,0xffda80,.26f*sky.warmth);
  float t=s.time;
  for(int i=0;i<16;i++)p.rect(c,p.lean*i/15-1,-29-i,2,1.1f,ink);
  blade(c,p,true,leaf,sky.daylight);
  blade(c,p,false,leaf,sky.daylight);
  feet(c,p,body);
  bodyLayers(c,p,body,sky);
  if(s.weather==Snow) {
    // A striped knitted scarf. The loose end trails in the wind.
    for(int i=0;i<10;i++){
      float y=-9+roundPx(1.4f*sinf(i*.42f-t*4)+i*.32f);
      p.rect(c,13+i,y,2,5,ink);
      p.rect(c,13+i,y+1,1,3,i%5<2?0xffcf9d:0xf17c7d);
    }
    p.rect(c,-18,-10,36,5,ink);
    p.rect(c,-17,-9,34,3,0xf17c7d);
    for(int x=-16;x<17;x+=6)p.rect(c,x,-9,2,3,0xffcd9c);
    p.rect(c,10,-11,5,7,ink);p.rect(c,11,-10,3,5,0xff9d83);
  }
  float look=p.gaze;
  float offset=p.sleep*2-p.joy-p.step*.42f;
  bool straining=s.activity==Lifting && activityBlend(s)>.8f && squat(t)>.56f;
  bool slurping=s.activity==Eating && activityBlend(s)>.8f && cycle(t,4)>.66f && cycle(t,4)<2.2f;
  float blink=curve(0,.082f,.2f,cycle(t+2,4.83f))+curve(0,.08f,.19f,cycle(t+2.3f,9.66f));
  for(int side=-1;side<=1;side+=2) {
    float x=side*(7-.62f*fabsf(p.turn))+look, y=-19+offset+side*.45f*p.roll;
    p.rect(c,side*10-2.3f+look*.91f,y+2.8f,4.6f,1.8f,blush);
    if(straining) {
      p.rect(c,x-1.4f*side-.7f,y-.5f,1.4f,1.4f,face);
      for(int j=-1;j<=1;j+=2)p.rect(c,x-.6f,y+j*1.05f-.5f,1.4f,1.2f,face);
    } else if(p.sleep>.58f||blink>.82f||(s.activity==Meditating&&activityBlend(s)>.45f)||(s.action==Breathe&&!s.thirsty)) {
      p.rect(c,x-2,y+1,4,1,face);
      p.rect(c,x-2,y,1,1,face);p.rect(c,x+1,y,1,1,face);
    } else if(p.joy>.37f) {
      p.rect(c,x-1,y-1,2,1,face);
      p.rect(c,x-2,y,1,1.5f,face);p.rect(c,x+1,y,1,1.5f,face);
    } else {
      float h=4-3*clip(blink+p.sleep);
      p.rect(c,x-1.35f,y-h*.5f,2.7f,h,face);
    }
  }
  float y=-16+offset;
  if(slurping){
    p.rect(c,look-1.5f,y,3,2.9f,face);
    p.rect(c,look-1,y+1.7f,2,1,0xff879a);
  }else if(p.sleep>.45f||p.surprise>.52f||straining){
    p.rect(c,look-1,y,2,2+(p.surprise>.52f),face);
  }else{
    p.rect(c,look-2.3f,y,1.2f,2,face);p.rect(c,look+1.1f,y,1.2f,2,face);
    p.rect(c,look-1.3f,y+1.3f,2.6f,p.joy>.4f?2.5f:1.5f,face);
    if(p.joy>.4f)p.rect(c,look-1,y+2.6f,2,1.1f,0xff879a);
  }
  if(p.sleep>.55f&&p.sleepAge>0)sleepBubble(c,p,p.x(look),p.y(y+1));
}
#include "ActivityArt.h"

void drops(Canvas c,const Scene &s,const Pose &p,bool front) {
  bool water=s.action==Water&&s.age<3.9f;
  bool snow=s.weather==Snow;
  if(!(snow||s.weather==Rain||s.weather==Storm||water))return;
  float t=water?s.age:s.time;
  int count=water?25:s.weather==Storm?90:c.w/5;
  for(int i=0;i<count;i++){
    unsigned h=randAt(123+i);
    if((i%4==0)!=front)continue;
    int y=roundPx(cycle(t*(snow?19+i%15:120+i%40)+h%256,240));
    int x=roundPx(cycle((h>>12)%c.w+(snow?12*sinf(t+i):-y*.21f),c.w));
    if(water){
      y=roundPx(cycle(t*104+h%129,129));
      x=p.cx+int((h>>12)%118)-59;
      if(y>t*104||y<104*(t-2.7f)||y>98)continue;
    }
    if(front && y>115 && y<195 && x>p.cx-54&&x<p.cx+54)continue;
    if(snow && !water) {
      if(i%4==0)c.sparkle(x,y,4,0xffffff);
      else c.box(x,y,3,3,0xf3fcff);
    } else {
      Color color=water?0x389ddb:0xb8e5ff;
      if(y<202) {
        c.box(x,y,2,5,color);c.box(x-(water?0:1),y+5,2,4,color);
        if(water)c.box(x-1,y+6,4,4,0x68ccff);
      }else if(y<219)c.box(x-4,201,9,2,0xdaf4fa);
    }
  }
}

void effects(Canvas c,const Scene &s,const Pose &p) {
  float a=s.age;
  if((s.weather==Rain||s.weather==Storm)&&p.sleep<.1f){
    float drip=cycle(s.time+1,5);
    int x=p.x(-26+p.lean+2*p.turn),y=p.y(-33+bladeFlex(p,true,26,27));
    if(drip<.94f) {
      int r=1+roundPx(drip*3);
      c.oval(x,y+r+2,r,r+1,0x6abaf7,1);
      c.box(x-1,y+3,2,2,cream);
    } else if(drip<1.65f) {
      float fall=drip-.94f;
      y+=roundPx(210*fall*fall);
      c.oval(x,y,3,5,0x75c8fd,1);
      c.box(x-1,y-1,2,2,cream);
    }
  }
  if(s.action==Love||s.action==Celebrate||s.action==Thanks) {
    for(int i=0;i<5;i++){
      float t=(a-i*.31f)/1.95f;
      if(t<=0||t>=1)continue;
      int x=p.cx+roundPx((i%2?-1:1)*(50+26*sinf(t*pi)));
      c.heart(x,roundPx(154-117*t),1+roundPx(2*sinf(pi*t)));
    }
  }
  if(s.action==Wind || s.wind>17) {
    float t=s.action==Wind?a:s.time;
    for(int i=0;i<7;i++){
      int x=roundPx(cycle(t*(94+10*i)+i*43,c.w+80))-40;
      int y=roundPx(45+(i*37)%142+11*sinf(t*4+i));
      if(s.minute<s.rise||s.minute>s.set)y=high(y,60);
      if(x>p.cx-64 && x<p.cx+64 && y>120)continue;
      if(i%2==0)c.box(x-28,y,23,2,cream);
      c.box(x-5,y,10,4,0x6bb96b);
      c.box(x-2,y-2,9,4,0xdafe98);
    }
  }
  if(s.action==Water)for(int i=-2;i<=2;i++){
    int h=roundPx(20*curve(1+i*.16f,3.8f,6,a));
    int x=p.cx+i*32;
    if(h>1)c.box(x-2,219-h,4,h,0x45835e);
    if(h>8)daisy(c,x,219-h,h/6, i%2?0xffaeac:cream,0xffbd47);
  }
  if(s.action==Celebrate)for(int i=0;i<36;i++) {
    int x=(int)(randAt(i+4)%c.w),y=roundPx(cycle(a*86+i*41,275));
    if(y>107&&x>p.cx-54&&x<p.cx+54)continue;
    c.sparkle(x,y,2+i%4,i%3==0?0xff92a5:i%3==1?0xffef8d:cream);
  }
}

float breathCycle(float age) {
  float phase=cycle(age,10);
  return ease(0,4,phase)*(1-ease(4,10,phase));
}

void breathingGuide(Canvas c,const Scene &s) {
  float amount=breathCycle(s.age);
  int r=roundPx(61+43*amount),x=c.w/2,y=120;
  Color rim=blend(0xb9e9fd,0xffea9a,amount);
  for(int i=0;i<180;i++){
    float a=pi*i/90;
    int px=x+roundPx(r*sinf(a)),py=y-roundPx(r*sinf(a+pi/2));
    c.box(px-2,py-2,5,5,rim);
    c.box(px-1,py-1,2,2,cream);
  }
  for(int i=0;i<6;i++){
    float a=i*pi/3+s.age*.095f;
    int u=x+roundPx(r*sinf(a)),v=y-roundPx(r*sinf(a+pi/2));
    daisy(c,u,v,3,i*10<=s.age?0xffee97:0xedfff3,i*10<=s.age?0xff8a69:0xa3c8d2);
  }
}

void reminderBubble(Canvas c,bool rest) {
  static const uint8_t font[][7]={
    {30,17,17,17,17,17,30}, // D
    {4,0,12,4,4,4,14},       // i
    {1,1,15,17,17,17,15},    // d
    {0,0,17,17,15,1,14},     // y
    {0,0,14,17,17,17,14},    // o
    {0,0,17,17,17,17,15},    // u
    {0,0,22,25,16,16,16},    // r
    {0,0,30,17,17,17,17},    // n
    {16,16,18,20,24,20,18},  // k
    {0,0,17,17,21,21,10},    // w
    {0,0,14,1,15,17,15},     // a
    {4,4,31,4,4,4,3},        // t
    {0,0,14,17,31,16,14},    // e
    {14,17,1,6,4,0,4},       // ?
    {17,17,17,31,17,17,17},  // H
    {0,0,0,0,0,4,8},         // ,
    {16,16,30,17,17,17,30},  // b
    {4,4,4,4,4,0,4}          // !
  };
  const char alphabet[]="Didyournkwate?H,b!";
  const char *lines[]={rest?"Hey, take":"Did you",rest?"a break!":"drink water?"};
  int cx=c.w/2,top=rest?28:39,half=rest?69:87,height=rest?55:63;
  c.panel(cx-half,top,half*2,height,ink,6);
  c.panel(cx-half+3,top+3,half*2-6,height-6,0xf0cd85,5);
  c.panel(cx-half+3,top+3,half*2-6,height-10,0xfff9dd,5);
  for(int i=0;i<5;i++){
    int r=12-2*i;
    c.box(cx-r,top+height+2*i,2*r,2,ink);
    c.box(cx-r+3,top+height-3+2*i,2*r-6,2,0xf0cd85);
  }
  for(int row=0;row<2;row++) {
    int length=0;
    while(lines[row][length])length++;
    int px=cx-length*6+1;
    int py=top+(rest?9+row*19:11+row*23);
    for(const char *ch=lines[row];*ch;ch++,px+=12) {
      if(*ch==' ')continue;
      int index=0;
      while(alphabet[index]&&alphabet[index]!=*ch)index++;
      if(!alphabet[index])continue;
      for(int j=0;j<7;j++)for(int k=0;k<5;k++){
        if(font[index][j]&(16>>k))c.box(px+k*2,py+j*2,2,2,ink);
      }
    }
  }
}
void garden(Canvas c,const Scene &s) {
  // Twelve foreground plants, with the exact daily count on the phone.
  int mid=c.w/2;
  for(int i=0;i<12;i++){
    int side=(i%2)?1:-1,index=i/2;
    int dx=(index%3)*25+14;
    int v=(index<3?185:208)-dx*dx/235;
    int x=mid+dx*side;
    bool open=i<s.flowers;
    float t=s.age;
    float grow=ease(.08f*i,.08f*i+.8f,t);
    int h=roundPx((open?25+i%4*3:10)*grow);
    int lean=roundPx(2.6f*sinf(t*2+i));
    c.oval(x,v,13,4,0x588758,1);
    c.oval(x,v-2,11,3,0x935f49,1);
    for(int j=0;j<h;j+=2)c.box(x-2+roundPx(float(lean*j)/h),v-3-j,4,2,ink);
    if(h<5)continue;
    for(int dir=-1;dir<=1;dir+=2) {
      int yy=v-8-(dir+1)*2;
      c.box(x+(dir>0?0:-8),yy,8,5,ink);
      c.box(x+(dir>0?5:-10),yy-2,5,4,ink);
      c.box(x+(dir>0?2:-7),yy+1,5,2,0x92e77b);
    }
    if(!open||grow<.72f)continue;
    static const Color petals[]={0xff8292,0xffcd62,0xe4b6ff,0xfff6e5,0xffab76,0xffabc9};
    int cy=v-4-h;
    for(int j=0;j<4;j++){
      int px=x+lean+roundPx(6*sinf(j*pi/2)),py=cy+roundPx(6*sinf((j+1)*pi/2));
      c.oval(px,py,6,6,ink);
      c.oval(px,py,4,4,petals[i%6]);
    }
    c.box(x+lean-4,cy-4,8,8,0xf6a841);c.box(x+lean-3,cy-3,6,5,0xffed8e);
    if(i==s.flowers-1)c.sparkle(x+lean+9,cy-11,2+roundPx(wave(t*5)*3),cream);
  }
}


void timer(Canvas c,const Scene &s) {
  float amount=s.timerAmount;
  if(amount<=0)return;
  int mid=c.w/2;
  static int16_t sine[450];
  if(!sine[90])for(int i=0;i<450;i++)sine[i]=roundPx(sinf(i*pi/180)*4096);
  // Compose the digits well inside the round safe area. A flower traces the
  // remaining arc as the counter shrinks, leaving an unbroken track behind.
  int r=111+roundPx((1-amount)*60);
  for(int i=0;i<360;i++){
    int x=mid+((r*sine[i]+2048)>>12),y=120-((r*sine[i+90]+2048)>>12);
    c.box(x-4,y-4,8,8,0x2e6055);
  }
  for(int i=0;i<360;i++){
    int x=mid+((r*sine[i]+2048)>>12),y=120-((r*sine[i+90]+2048)>>12);
    c.box(x-2,y-2,4,4,i<s.remaining*360?0xffed95:0x72978b);
  }
  for(int i=0;i<12;i++){
    int x=mid+roundPx(r*sinf(i*pi/6)),y=120-roundPx(r*sinf((i+3)*pi/6));
    c.box(x-1,y-1,3,3,cream);
  }
  float a=s.remaining*2*pi;
  daisy(c,mid+roundPx((r-1)*sinf(a)),120-roundPx((r-1)*sinf(a+pi/2)),3,0xfffbe4,0xf99049);

  int y=roundPx(114*amount)-35;
  int hours=s.seconds/3600;
  int values[8]={hours/10,hours%10,10,s.seconds/600%6,s.seconds/60%10,10,s.seconds/10%6,s.seconds%10};
  int cell=hours?4:6, w=hours?180:174, h=58;
  int x=mid-w/2;
  c.panel(x,y-h/2,w,h+4,ink,6);
  c.panel(x+3,y-h/2+3,w-6,h-2,0xe0b87d,5);
  c.panel(x+3,y-h/2+3,w-6,h-6,0xfff7d9,5);
  c.box(x+15,y-h/2+3,w-30,3,0xfffff4);
  static const uint8_t digits[][7]={
    {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},
    {14,17,1,6,8,16,31},{30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},
    {6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},{14,17,17,15,1,2,12}};
  int px=mid-cell*(hours?41:26)/2;
  for(int i=hours?0:3;i<8;i++) {
    int v=values[i];
    if(v==10) {
      c.box(px+cell/2,y-cell*2,cell,cell,0x59865b);
      c.box(px+cell/2,y+cell,cell,cell,0x59865b);
      px+=3*cell;
    }else{
      for(int j=0;j<7;j++)for(int k=0;k<5;k++)if(digits[v][j]&(16>>k))
        c.box(px+cell*k,y-cell*7/2+j*cell,cell+1,cell+1,ink);
      px+=6*cell;
    }
  }
  if(s.phase==Running||s.phase==Finished)return;
  y=roundPx(5+amount*28);
  c.panel(mid-13,y-10,26,20,ink,3);
  if(s.phase==Paused){
    for(int dx=-6;dx<=2;dx+=8)c.box(mid+dx,y-6,4,12,cream);
  }else{
    for(int dx=-4;dx<=6;dx+=2)c.box(mid+dx,y-4+dx/2,2,9-dx,cream);
  }
}
// 12-hour page, adapted to a 240-pixel round bezel. One minute subtends
// half a degree. Display and hit testing use the same angle quantization.
int angleMinute(int x,int y) {
  static int octant[513];
  if(!octant[512]){
    int i=0;
    for(int m=0;m<=90;m++){
      float angle=(m+.5f)*pi/360;
      int limit=low(512,int(512*sinf(angle)/sinf(angle+pi/2)));
      while(i<=limit)octant[i++]=m;
    }
  }
  int a=high(x,-x),b=high(y,-y);
  if(!a&&!b)return 0;
  int m=a>b?180-octant[512*b/a]:octant[512*a/b];
  if(y>0)m=360-m;
  if(x<0)m=720-m;
  return m%720;
}
int halfStart(const Scene &s) {return 720*(s.half<0?int(s.minute>=720):s.half);}
struct Minute {
  uint8_t n,ids[3];
  int at(int r)const {
    if(!n)return -1;
    return ids[low(n-1,high(0,r-16)*n/89)];
  }
};
static Minute busy[720];
void mapSlots(const Scene &s) {
  for(auto &m:busy)m.n=0;
  int offset=halfStart(s);
  for(int i=0;i<s.count;i++) {
    auto &slot=s.slots[i];
    for(int j=high(slot.start-offset,0);j<low(slot.end-offset,720);j++){
      auto &m=busy[j];
      if(m.n<3)m.ids[m.n++]=i;
    }
  }
}
void ray(Canvas c,int x,int y,float angle,int from,int to,int size,Color col){
  float dx=sinf(angle),dy=-sinf(angle+pi/2);
  for(int i=from;i<=to;i++)c.box(x+roundPx(dx*i)-size/2,y+roundPx(dy*i)-size/2,size,size,col);
}
// Read the original one-bit mask backwards from each display pixel. Blending
// adjacent samples keeps diagonal stems continuous at the dial's native size.
int labelBit(const Slot &slot,int u,int v) {
  if(unsigned(u)>=labelWidth || unsigned(v)>=labelHeight)return 0;
  int k=v*labelWidth+u;
  return (slot.label[k/8]>>(7-k%8))&1;
}
float labelInk(const Slot &slot,float u,float v) {
  int a=int(floorf(u)),b=int(floorf(v));
  float x=u-a,y=v-b;
  float top=labelBit(slot,a,b)*(1-x)+labelBit(slot,a+1,b)*x;
  float bottom=labelBit(slot,a,b+1)*(1-x)+labelBit(slot,a+1,b+1)*x;
  return top*(1-y)+bottom*y;
}

struct DialLabel {
  int left=labelWidth,right=-1,top=labelHeight,bottom=-1;
  explicit DialLabel(const Slot &slot) {
    for(int v=0;v<labelHeight;v++)for(int u=0;u<labelWidth;u++){
      if(!labelBit(slot,u,v))continue;
      left=low(left,u);right=high(right,u);
      top=low(top,v);bottom=high(bottom,v);
    }
  }
  // Match the two-pixel cells used by the wedges, and reserve space for
  // the pivot, sprout and AM/PM badge.
  bool inside(int id,int x,int y) const {
    if((y<-90 && x>=-13 && x<=13) || (y<0 && y>=-26 && x>=-11 && x<=11))return false;
    int r2=x*x+y*y;
    if(r2<20*20 || r2>101*101)return false;
    int u=(x|1),v=(y|1);
    auto &bin=busy[angleMinute(u,v)];
    return bin.at(int(sqrtf(float(u*u+v*v))))==id;
  }
  bool place(Canvas c,int x,int y,const Slot &slot,int id,Color fill,
             int cx,int cy,float dx,float dy,float scale) const {
    // The baseline always runs left-to-right, including on the left half.
    if(dx<0){dx=-dx;dy=-dy;}
    float w=(right-left+1)*.5f*scale+1.5f,h=(bottom-top+1)*.5f*scale+1.5f;
    if(!inside(id,cx,cy))return false;
    for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)
      if(!inside(id,cx+roundPx(dx*i*w-dy*j*h),cy+roundPx(dy*i*w+dx*j*h)))return false;

    int rx=roundPx(fabsf(dx)*w+fabsf(dy)*h),ry=roundPx(fabsf(dy)*w+fabsf(dx)*h);
    // Overlap bands can change inside the box. Validate the whole footprint
    // before erasing the hands behind it or painting a single letter.
    float inverse=1/scale;
    for(int pass=0;pass<2;pass++)for(int j=-ry;j<=ry;j++)for(int i=-rx;i<=rx;i++){
      float u=i*dx+j*dy,v=j*dx-i*dy;
      if(fabsf(u)>w || fabsf(v)>h)continue;
      if(!pass){
        if(!inside(id,cx+i,cy+j))return false;
        continue;
      }
      float alpha=labelInk(slot,(left+right)*.5f+u*inverse,(top+bottom)*.5f+v*inverse);
      c.box(x+cx+i,y+cy+j,1,1,blend(fill,ink,alpha));
    }
    return true;
  }
};

void drawDialLabel(Canvas c,int x,int y,const Slot &slot,int id,int a,int b,Color fill) {
  DialLabel label(slot);
  if(label.right<0)return;
  float angle=(a+b)*pi/720;
  float dx=sinf(angle),dy=-sinf(angle+pi/2);
  // Follow the slice out from the center. In a shared band there may be
  // more room along its arc, or across it, than along the radius.
  const int radii[]={64,70,60,76,54,82,44,88,36};
  for(int size=0;size<2;size++){
    float scale=size==0?1.f:.84f;
    for(int direction=0;direction<3;direction++){
      float ux=direction==0?dx:direction==1?-dy:1;
      float uy=direction==0?dy:direction==1?dx:0;
      for(int r:radii)
        if(label.place(c,x,y,slot,id,fill,roundPx(dx*r),roundPx(dy*r),ux,uy,scale))return;
    }
  }
}
void dial(Canvas c,const Scene &s) {
  if(s.dialAmount<=0)return;
  mapSlots(s);
  constexpr Color colors[]={0xffc1b4,0xffe28b,0xa4e2c3,0xcac4f9,0xaedafd,0xffc9df};
  int x=c.w/2,y=120+roundPx((1-s.dialAmount)*240),offset=halfStart(s);
  c.oval(x,y,118,118,ink);
  c.oval(x,y,114,114,0xfff6d9);
  c.oval(x,y,104,104,0xfffdf0);
  for(int v=-102;v<102;v+=2)for(int u=-102;u<102;u+=2) {
    int d=(u+1)*(u+1)+(v+1)*(v+1);
    if(d>=10404||d<196)continue;
    int m=angleMinute(u+1,v+1);
    auto &bin=busy[m];
    if(!bin.n)continue;
    int id=bin.at(bin.n==1?0:int(sqrtf(float(d))));
    auto &slot=s.slots[id];
    Color fill=colors[id%6];
    if(slot.start<=s.minute&&slot.end>s.minute)fill=blend(fill,0xffb566,.23f);
    c.box(x+u,y+v,2,2,fill);
  }
  for(int i=0;i<60;i++){
    if(i%5==0)ray(c,x,y,i*pi/30,103,110,4,ink);
    else ray(c,x,y,i*pi/30,107,109,2,0x7e9e7f);
  }
  for(int i=0;i<s.count;i++){
    int a=high(0,s.slots[i].start-offset),b=low(720,s.slots[i].end-offset);
    if(a>=b)continue;
    for(int j=0;j<2;j++)ray(c,x,y,(j==0?a:b)*pi/360,14,102,2,0x55876b);
  }
  // Keep hands behind labels. The little sprout is the clock pivot.
  if((s.minute>=720)==(offset!=0)){
    ray(c,x,y,s.minute*pi/360,0,51,5,ink);
    ray(c,x,y,s.minute*pi/30,0,89,3,ink);
    ray(c,x,y,s.minute*pi/30,82,90,3,0xef705f);
  }
  // Label each slice when its ink fits. Narrow segments remain tappable.
  for(int i=0;i<s.count;i++){
    auto &slot=s.slots[i];
    int a=high(0,slot.start-offset),b=low(720,slot.end-offset);
    if(a>=b)continue;
    Color fill=colors[i%6];
    if(slot.start<=s.minute&&slot.end>s.minute)fill=blend(fill,0xffb566,.23f);
    drawDialLabel(c,x,y,slot,i,a,b,fill);
  }
  c.oval(x,y,19,19,ink,1);c.oval(x,y,16,16,pet,1);
  c.box(x-8,y-2,3,5,face);c.box(x+5,y-2,3,5,face);
  c.box(x-11,y+4,4,2,blush);c.box(x+7,y+4,4,2,blush);
  c.box(x-2,y+5,4,2,face);c.box(x-3,y+3,2,2,face);c.box(x+1,y+3,2,2,face);
  c.box(x-1,y-22,3,8,ink);
  c.box(x-10,y-23,10,5,ink);c.box(x-8,y-22,6,3,shoot);
  c.box(x+1,y-25,10,6,ink);c.box(x+3,y-24,6,3,shoot);
  // Morning sun or evening crescent inside the top medallion.
  c.oval(x,y-103,12,12,ink,1);
  if(offset==0) {
    c.oval(x,y-103,5,5,0xffdc77,1);
    for(int i=0;i<8;i++)ray(c,x,y-103,i*pi/4,7,9,2,0xffdf7a);
  } else {
    c.oval(x,y-103,7,7,0xffe088,1);
    c.oval(x+3,y-106,6,6,ink,1);
    c.sparkle(x+4,y-107,2,cream);
  }
}

void sign(Canvas c,const Scene &s) {
  if(!s.sign||s.signAmount<=0)return;
  int mid=c.w/2,y=roundPx(128*s.signAmount)-82;
  c.panel(mid-90,y-5,180,70,ink,5);
  c.panel(mid-87,y-2,174,64,0xeab671,4);
  c.panel(mid-87,y-2,174,60,0xfff5d6,4);
  for(int i=-1;i<=1;i+=2){
    c.box(mid+i*44-4,y-12,8,16,ink);
    c.box(mid+i*44-1,y-10,3,11,0x83b677);
  }
  for(int j=0;j<signHeight;j++)for(int i=0;i<signWidth;i++) {
    int bit=j*signWidth+i;
    if(s.sign[bit/8]&(128>>(bit%8)))c.box(mid-signWidth/2+i,y+2+j,1,1,ink);
  }
  daisy(c,mid+77,y+55,3,0xff9795,0xffe76c);
}
} // namespace

int hitSlot(const Scene &s,int x,int y){
  x-=120;y-=120;
  int r=roundPx(sqrtf(x*x+y*y));
  if(r<19||r>102||(y<-91&&x>=-12&&x<=12))return -1;
  mapSlots(s);
  return busy[angleMinute(x,y)].at(r);
}

void render(uint16_t *pixels,int width,const Scene &s) {
  Canvas c={pixels,width};
  Sky sky(s);
  Pose p(s,width/2);
  skyLayer(c,s,sky);
  landscape(c,s,sky,p);
  if(s.weather==Rain||s.weather==Storm){
    c.oval(p.cx,210,74,10,blend(sky.p.city,sky.p.cloud,.4f));
    c.box(p.cx-44,215,18,2,sky.p.cloud);
    c.box(p.cx+17,213,16,2,sky.p.cloud);
  }
  if(s.action==Breathe&&!s.thirsty)breathingGuide(c,s);
  if(s.action==Garden&&!s.thirsty) {
    c.oval(c.w/2,202,145,66,sky.p.farHill);
    c.oval(c.w/2,207,145,66,sky.p.hill);
  }
  Color shade=s.weather==Snow?0xabc4da:sky.p.grass;
  int rx=roundPx(p.sx*(55-p.hop*13));
  if(s.action==Breathe) {
    c.oval(p.shadeX,195,rx,4,shade);
  }else c.oval(p.shadeX,p.shadeY,rx,6,blend(shade,sky.p.hill,.30f));
  if(s.action!=Breathe)c.oval(p.shadeX,p.shadeY,rx*3/4,4,shade);
  if(p.hop<.1f&&s.action!=Breathe)for(int i=0;i<2;i++){
    int w=roundPx(p.scale*13-p.lift[i]*.45f);
    c.oval(p.toe[i],p.shadeY,w,2,blend(shade,ink,.33f));
  }
  drops(c,s,p,false);
  if(activityBlend(s)>0)activityBehind(c,s,p);
  character(c,s,p,sky);
  if(activityBlend(s)>0)activityFront(c,s,p);
  drops(c,s,p,true);
  if(!s.thirsty)effects(c,s,p);
  if(!s.thirsty&&s.action!=BreakTime)visit(c,s,p,sky);
  if(s.action==Garden&&!s.thirsty)garden(c,s);
  if(s.action==BreakTime) {
    reminderBubble(c,true);
  }else if(s.thirsty) {
    reminderBubble(c,false);
    // If an actual meeting becomes due, its brief sign can coexist below
    // the water question. The question never yields to another timer.
    if(s.signAmount>0&&s.sign) {
      c.panel(width/2-87,120,174,64,ink,5);
      c.panel(width/2-84,123,168,58,0xfff5d6,4);
      for(int bit=0;bit<signBytes*8;bit++)
        if(s.sign[bit/8]&(128>>(bit%8)))c.box(width/2-80+bit%160,126+bit/160,1,1,ink);
    }
  }else{
    timer(c,s);
    dial(c,s);
    sign(c,s);
  }
}
} // namespace Leaf

