// Compile this test alone. Including the renderer makes its internal pose
// coordinates and coverage masks available without exposing a production API.
#include "../Leaf/Scene.cpp"
#include "../Leaf/Pet.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace Leaf;
static uint16_t pixels[360*240],mask[360*240];

static void checkCalendar(){
  assert(gardenDay(1709182800,0)==59); // leap day
  assert(gardenDay(1709269200,0)==60);
  assert(gardenDay(1767243600,0)==1);
  assert(gardenDay(1798693200+86399,86399)==365);
  assert(gardenDay(1797483600,0)==351);
  // The same local March 1 at UTC+14, UTC+05:30, UTC and UTC-10.
  for (int minutes : {840,330,0,-600}) {
    Pet p;
    uint32_t utc = 1772323200 - minutes * 60;
    p.clock(utc-1,86399,360,1080,Clear,0,minutes>0);
    assert(seasonAt(p.scene.day)==Winter);
    p.tick(1000);
    assert(seasonAt(p.scene.day)==Spring);
  }
  uint32_t change[]={1772341200,1780286400,1788235200,1796101200};
  Season expected[]={Spring,Summer,Autumn,Winter};
  for(int i=0;i<4;i++){
    Pet p;
    p.clock(change[i]-1,86399,420,1000,Clear,0);
    assert(seasonAt(p.scene.day)==expected[(i+3)%4]);
    p.tick(1000);
    assert(seasonAt(p.scene.day)==expected[i]);
    p.clock(change[i]+86300,86300,420,1000,Clear,0);
    assert(seasonAt(p.scene.day)==expected[i]);
  }
}

static void checkMotion(){
  Scene s;
  int steps=0;
  for(int f=1;f<8000;f++){
    float now=f*.01f;
    Trail before(now-.01f),after(now);
    assert(fabsf(after.x-before.x)<.34f);
    assert(after.depth>=0 && after.depth<=1.01f);
    assert(after.lift[0]*after.lift[1]==0);
    for(int foot=0;foot<2;foot++){
      if(!before.lift[foot] && after.lift[foot]>.001f)steps++;
      if(before.lift[foot]==0 && after.lift[foot]==0 && before.step>.12f && after.step>.12f) {
        assert(fabsf(before.toes[foot]-after.toes[foot])<.01f);
        assert(fabsf(before.soleY[foot]-after.soleY[foot])<.01f);
      }
    }
  }
  assert(steps>=34);
  s.action=Nap;
  auto at=[&](float time){s.age=s.time=time;return Bubble(Pose(s,120));};
  auto start=at(1.45f),full=at(2.4f),high=at(3.52f),pop=at(3.83f),next=at(7.72f);
  assert(start.r>0 && start.r<full.r && full.r<high.r);
  assert(high.dy<full.dy-55 && pop.pop>.3f && pop.pop<1);
  assert(high.dx>0 && next.dx<0);
  s=Scene();
  s.phase=Running;s.timerAmount=1;
  assert(fabsf(Pose(s,120).scale-.54f)<.001f);
  s.seconds=489;s.thirsty=true;
  render(mask,240,s);
  s.seconds=1214;s.remaining=.31f;
  render(pixels,240,s);
  assert(!memcmp(pixels,mask,240*240*2));
}
static void checkActivityPoses(){
  Scene s;
  s.activityAmount=1;
  // Only the base sprite paints Leaf's skin. An activity may dress the two
  // feet, but must not add limbs of its own, even during a transition.
  for(int kind=AtWork;kind<=Painting;kind++){
    s.activity=kind;
    for(int i=0;i<180;i++){
      s.time=i/24.f;
      s.activityAmount=i<12?i/12.f:1;
      Pose p(s,120);
      memset(mask,0,sizeof(mask));
      activityBehind({mask,240},s,p);
      activityFront({mask,240},s,p);
      for(int j=0;j<240*240;j++){
        assert(mask[j]!=pack(pet) && mask[j]!=pack(0x4aa96c));
      }
      if(i<12 || (kind!=Eating && kind!=Lifting))continue;
      int stance=kind==Eating?37:30;
      for(int foot=0;foot<2;foot++){
        assert(p.toe[foot]==120+(foot?stance:-stance));
        assert(p.sole[foot]==208 && p.lift[foot]==0);
        assert(mask[(p.sole[foot]-3)*240+p.toe[foot]]==0);
      }
    }
  }
  s.activity=Eating;
  s.time=.85f;Pose dipping(s,120);
  s.time=1.6f;Pose rising(s,120);
  assert(dipping.y(-15)>rising.y(-15)+8);
  s.time=2.65f;assert(Pose(s,120).joy>.9f);
  s.activity=Lifting;
  s.time=1.6f;int lowBar=barHeight(s,Pose(s,120));
  s.time=2.8f;assert(lowBar-barHeight(s,Pose(s,120))>16);
  puts("Two planted feet, prop layers, lunch and squat cycles passed.");
}
static void checkSky(){
  Scene s;
  for(int weather=0;weather<=Storm;weather++){
    s.weather=weather;
    for(int i=0;i<2;i++){
      s.rise=i?324:434;s.set=i?1230:990;
      for(int t=0;t<1440;t++){
        s.minute=t;
        Sky a(s);
        s.minute=t+1;
        Sky b(s);
        assert(fabsf(b.daylight-a.daylight)<.03f);
        if(t>=s.rise&&t<=s.set){
          assert(b.sunX>=a.sunX);
          if(t==s.rise || t==s.set)assert(a.sunY>=125);
        }
        if(t==(s.rise+s.set)/2)assert(a.sunY<=35);
        for(int k=0;k<24;k+=8){
          int l=(a.p.top>>k)&255,r=(b.p.top>>k)&255;
          assert(r-l<=7 && l-r<=7);
        }
      }
    }
  }
}
static void checkCrescent(){
  int total=0,clipped=0;
  for(int width:{240,360}){
    for(int mode=0;mode<6;mode++){
      Scene s;
      s.minute=1340;s.day=351;s.wind=9;s.weather=mode==1?Cloudy:Clear;
      if(mode==2)s.action=Nap;
      if(mode==3){s.phase=Running;s.timerAmount=1;}
      if(mode==4)s.thirsty=true;
      if(mode==5)s.action=Garden;
      int bad=0,worst=0,first=-1;
      for(int f=0;f<800;f++){
        s.age=s.time=.1f*f;
        Crescent disk(width/2,s);
        memset(mask,0,sizeof(mask));
        disk.draw({mask,width},0xffefb0);
        render(pixels,width,s);
        int n=0,covered=0,lower=0;
        for(int y=disk.y-disk.r;y<disk.y+disk.r;y++){
          for(int x=disk.x-disk.r;x<disk.x+disk.r;x++){
            int i=y*width+x;
            if(!mask[i])continue;
            n++;if(y>=disk.y+disk.r-2)lower++;
            float dx=x-width/2+.5f,dy=y-119.5f;
            if((width==240&&dx*dx+dy*dy>=14400)||pixels[i]!=mask[i])covered++;
          }
        }
        assert(n>80 && lower>0);
        if(covered){
          if(first<0)first=f;
          bad++;if(covered>worst)worst=covered;
        }
        total++;
      }
      if(bad)printf("Width %d, mode %d, covered frames %d, first %.1f, max covered pixels %d\n",width,mode,bad,first*.1,worst);
      clipped+=bad;
    }
  }
  printf("Crescent test: %d frames, %d clipped.\n",total,clipped);fflush(stdout);
  assert(!clipped);
}
int main(){
  checkCalendar();
  checkMotion();
  checkActivityPoses();
  checkSky();
  checkCrescent();
  puts("Season boundaries, stance, sleep, timer, water, sun and moon passed.");
}
