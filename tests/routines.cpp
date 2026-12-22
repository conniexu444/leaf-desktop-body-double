#include "../Leaf/Pet.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace Leaf;

void setTime(Pet &p,uint32_t midnight,int seconds) {
  p.clock(midnight+seconds,seconds,420,1030,0,0);
  p.tick(p.now);
}

void checkBreaks(uint32_t today) {
  Pet p;
  assert(!p.setBreaks(300909));
  assert(p.setBreaks(300920) && p.breaks.due==0);
  setTime(p,today,10*3600);
  uint32_t water=p.routine.due;
  assert(p.breaks.due==today+10*3600+1800);
  assert(p.start(5000));
  p.tick(1799999);
  assert(p.scene.action==Idle);
  p.tick(1800000);
  assert(p.scene.action==BreakTime && p.scene.page==Countdown);
  assert(p.breaks.due==water && p.routine.due==water);
  p.tick(1814999);
  assert(p.scene.action==BreakTime);
  p.tick(1815000);
  assert(p.scene.action==Idle && p.left==3185000);
  p.tick(3600000);
  assert(p.scene.action==BreakTime && p.routine.waiting);
  p.tap();
  assert(p.scene.action==Idle && p.scene.phase==Running && p.routine.waiting);
  assert(p.drink());
  p.stop();
  p.tick(3610000);
  auto scheduled=p.breaks.due;
  assert(p.special(BreakTime));
  p.endBreak();
  assert(p.breaks.due==scheduled);
  p.tick(5400000,true);
  assert(p.breaks.waiting && p.scene.action==Idle);
  p.tick(5400040);
  assert(p.scene.action==BreakTime);
  assert(p.setBreaks(920) && p.scene.action==Idle && !p.breaks.due);
  assert(p.setBreaks(300920));
  setTime(p,today,20*3600);
  assert(p.scene.action==Idle && p.breaks.due==today+86400+9*3600);
  setTime(p,today+86400,9*3600);
  assert(p.scene.action==BreakTime);
  uint8_t sign[signBytes]={};
  p.notify(sign,5000);
  assert(p.scene.action==Idle && !p.special(BreakTime));
  puts("Break scheduling, quiet hours, dismissal, timeout and overlapping reminders passed.");
}

int main(){
  constexpr uint32_t today=1797483600;
  checkBreaks(today);
  Pet p;
  setTime(p,today,8*3600+59*60);
  assert(p.routine.due==today+9*3600 && !p.routine.waiting);
  p.tick(60000);
  assert(p.scene.thirsty && p.routine.waiting);
  p.tap();p.swipe(-1);p.page(Home);
  p.tick(60000+3600*1000);
  assert(p.scene.thirsty && !p.special(Breathe));
  assert(p.water(920)&&p.routine.period==0);
  assert(p.scene.thirsty);
  p.tick(60000+3600*1000*14);
  assert(p.scene.thirsty);
  // Recreate a reboot using exactly the bytes persisted by Preferences.
  Pet restored;
  std::memcpy(&restored.routine,&p.routine,sizeof(Routine));
  setTime(restored,today+86400,9*3600);
  assert(restored.scene.thirsty);
  assert(restored.drink() && !restored.scene.thirsty);
  assert(!restored.drink() && restored.routine.due==0);
  assert(!restored.water(600921+4));
  assert(restored.water(300920));
  assert(restored.routine.due==restored.epoch+1800);
  restored.tick(1800000);
  assert(restored.scene.thirsty);
  assert(restored.drink() && restored.routine.due==restored.epoch+1800);
  setTime(restored,today+86400,21*3600);
  assert(restored.routine.due==today+2*86400+9*3600);
  assert(restored.special(Breathe));
  restored.tick(1859999);assert(restored.scene.action==Breathe);
  restored.tick(1860000);assert(restored.scene.action==Idle);
  restored.start(60);
  restored.tick(1860001);
  restored.remind();
  restored.tap();restored.swipe(-1);
  assert(restored.scene.thirsty&&restored.scene.phase==Running);
  restored.tick(1920000);
  assert(restored.scene.thirsty && restored.routine.flowers==1);
  restored.drink();
  restored.stop();restored.start(3);restored.toggle();
  restored.tick(1930000);restored.stop();
  assert(restored.scene.flowers==1 && restored.special(Garden));
  setTime(restored,today+2*86400,4*3600);
  assert(restored.scene.flowers==0 && !restored.scene.thirsty);
  puts("Water window, acknowledgement, persistence, breathing and garden passed.");
}
