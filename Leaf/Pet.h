#pragma once
#include "Scene.h"
#include "Routine.h"
#include <string.h>

namespace Leaf {
// Caller provides the monotonic clock, including during a USB disconnect.
struct Pet {
  Scene scene;
  Routine routine;
  // Independent schedule. Never change the saved water question or flower count.
  Routine breaks;
  Pet() { breaks.period=0; }
  bool setBreaks(uint32_t value) {
    if(!breaks.configure(value))return false;
    breaks.waiting=false;
    breaks.schedule(epoch,localSeconds);
    if(!breaks.period && scene.action==BreakTime)act(Idle);
    return true;
  }
  void endBreak() {if(scene.action==BreakTime)act(Idle);}
  bool showBreak() {
    if(showing || scene.phase==Finished || scene.action!=Idle || previewLeft)return false;
    act(BreakTime);
    return true;
  }
  void syncBreaks() {
    if(localSeconds<int(breaks.open*3600) || localSeconds>=int(breaks.close*3600))
      breaks.waiting=false;
    breaks.sync(epoch,localSeconds);
  }
  bool water(uint32_t value){
    if(!routine.configure(value))return false;
    if(!routine.waiting)routine.schedule(epoch,localSeconds);
    return true;
  }
  void remind() {
    routine.waiting=true;routine.due=0;scene.thirsty=true;
  }
  bool drink() {
    if(!routine.acknowledge(epoch,localSeconds))return false;
    scene.thirsty=false;
    if(scene.page==Home && scene.phase!=Finished)act(Thanks);
    return true;
  }
  bool special(int id) {
    if(id==BreakTime)return showBreak();
    if(routine.waiting||(id!=Breathe&&id!=Garden))return false;
    page(Home);act(id);return true;
  }
  uint32_t now=0,last=0,actionStart=0,finished=0;
  uint32_t total=0,left=0;
  int32_t localSeconds=43200;
  bool eastOfUTC=false;
  uint32_t epoch=0,subsecond=0;
  uint32_t showing=0;
  float timerSlide=0,signSlide=0,dialSlide=0;
  int direction=1;
  uint32_t preset=1500;
  uint32_t previewLeft=0;
  float activitySlide=0;
  int previewID=Unscheduled;
  bool preview(int id) {
    if(id<Unscheduled||id>Painting)return false;
    if(id==Unscheduled){previewLeft=0;return true;}
    if(routine.waiting||showing||scene.phase==Finished||scene.page!=Home||scene.action!=Idle)return false;
    previewID=id;previewLeft=12000;return true;
  }
  void page(int target) {
    if(scene.phase==Finished){scene.phase=Off;left=total=0;act(Idle);}
    previewLeft=0;showing=0;scene.page=target;scene.half=-1;
    if(target!=Home&&(scene.action==Nap||scene.action>=Breathe))act(Idle);
  }
  void swipe(int sign) {
    if(scene.action==BreakTime){act(Idle);return;}
    if(routine.waiting)return;
    if(showing){showing=0;return;}
    if(scene.page==Home)direction=sign;
    page((scene.page+(sign==direction?1:2))%3);
  }
  void flipHalf() {
    scene.half=1-(scene.half<0?int(scene.minute>=720):scene.half);
  }
  uint8_t card[signBytes]={};

  void clock(uint32_t utc,int local,int rise,int set,int weather,int wind,bool east=false) {
    eastOfUTC=east;
    epoch=utc;localSeconds=local;subsecond=0;
    scene.day=gardenDay(epoch+(eastOfUTC?86400U:0U),localSeconds);
    syncBreaks();
    routine.sync(epoch,localSeconds);
    scene.rise=rise;scene.set=set;scene.weather=weather;scene.wind=wind;
  }
  void act(int id) {
    previewLeft=0;scene.action=id;
    actionStart=now;
    scene.age=0;
  }
  bool start(uint32_t seconds) {
    if(!seconds||seconds>86400)return false;
    preset=seconds;
    left=total=seconds*1000;
    page(Countdown);
    scene.phase=Running;
    act(Idle);
    return true;
  }
  bool toggle() {
    if(scene.phase==Paused)scene.phase=Running;
    else if(scene.phase==Running)scene.phase=Paused;
    else return false;
    return true;
  }
  void stop() {
    scene.phase=Off;left=total=0;
    if(scene.page==Countdown)page(Home);
    if(scene.action==Celebrate)act(Idle);
  }
  void notify(const uint8_t *mask,uint32_t duration) {
    previewLeft=0;memcpy(card,mask,signBytes);
    scene.sign=card;
    showing=duration;
    if(scene.action==Nap||scene.action==BreakTime)act(Idle);
  }
  void tap() {
    if(scene.action==BreakTime){act(Idle);return;}
    if(routine.waiting)return;
    if(showing)showing=0;
    else if(previewLeft)previewLeft=0;
    else if(scene.phase==Finished)stop();
    else if(scene.page==Countdown) {
      if(scene.phase==Off)start(preset);
      else toggle();
    }else if(scene.page==Schedule)flipHalf();
    else act(scene.action==Nap||scene.action>=Breathe?Idle:Love);
  }
  void tick(uint32_t ms,bool pairing=false) {
    uint32_t elapsed=ms-last;
    now=last=ms;
    subsecond+=elapsed;
    epoch+=subsecond/1000;
    localSeconds=(localSeconds+subsecond/1000)%86400;
    bool second=subsecond>=1000;
    subsecond%=1000;
    if(second) {
      if(localSeconds==0 || (epoch-localSeconds)/86400!=routine.day)
        scene.day=gardenDay(epoch+(eastOfUTC?86400U:0U),localSeconds);
      routine.sync(epoch,localSeconds);
      syncBreaks();
    }
    scene.thirsty=routine.waiting;
    if(scene.thirsty&&(scene.action==Breathe||scene.action==Garden))act(Idle);
    scene.minute=(localSeconds+subsecond*.001f)/60;
    scene.time=(now%3600000)*.001f;
    showing=showing>elapsed?showing-elapsed:0;
    if(scene.phase==Running) {
      if(left<=elapsed) {
        left=0;scene.phase=Finished;finished=now;
        if(routine.flowers<9999)routine.flowers++;
        scene.page=Home;
        act(Celebrate);
      }else left-=elapsed;
    } else if(scene.phase==Finished&&now-finished>12000)stop();
    scene.flowers=routine.flowers;
    scene.age=scene.action==Idle ? 0 : (now-actionStart)*.001f;
    static const uint32_t duration[]={0,3600,6100,5100,1200000,5500,60000,90000,3300,15000};
    if(scene.action!=Idle&&now-actionStart>=duration[scene.action])act(Idle);
    if(scene.phase==Finished&&scene.action==Idle)act(Celebrate);
    if(breaks.waiting && !pairing && showBreak())breaks.acknowledge(epoch,localSeconds);
    scene.seconds=scene.phase==Off?preset:(left+999)/1000;
    scene.remaining=total?float(left)/total:1;
    bool ring=scene.page==Countdown&&!showing;
    animate(dialSlide,scene.dialAmount,scene.page==Schedule&&!showing&&!routine.waiting,elapsed/550.f);
    animate(timerSlide,scene.timerAmount,ring,elapsed/800.f);
    animate(signSlide,scene.signAmount,showing>0,elapsed/570.f);
    previewLeft=previewLeft>elapsed&&!scene.thirsty?previewLeft-elapsed:0;
    int target=previewLeft?previewID:activityAt(scene.slots,scene.count,epoch);
    if(scene.action!=Idle || scene.page!=Home || showing || scene.thirsty)target=Unscheduled;
    if(!activitySlide)scene.activity=target;
    bool active=target!=Unscheduled && target==scene.activity;
    animate(activitySlide,scene.activityAmount,active,elapsed/(active?520.f:320.f));
    if(!activitySlide)scene.activity=target;
  }
  static void animate(float &slide,float &amount,bool on,float dt) {
    slide+=on?dt:-dt;
    slide=slide<0?0:slide>1?1:slide;
    amount=slide*slide*(3-2*slide);
  }
};
} // namespace Leaf
