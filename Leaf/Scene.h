#pragma once
#include <stdint.h>

namespace Leaf {
enum Weather { Clear, Fair, Cloudy, Mist, Rain, Snow, Storm };
enum Action { Idle, Love, Water, Wind, Nap, Celebrate, Breathe, Garden, Thanks, BreakTime };
// Wire IDs also index the two square widget catalogs.
enum Activity { Unscheduled, AtWork, Lifting, Reading, Eating, CoffeeBreak,
                OutWalking, Meditating, Sleeping, Cooking, Painting };
enum TimerPhase { Off, Running, Paused, Finished };
constexpr int signWidth = 160, signHeight = 52;
constexpr int signBytes = signWidth * signHeight / 8;

enum Page { Home, Countdown, Schedule };
enum Season { Winter, Spring, Summer, Autumn };

// A 365-day art calendar. Both sides of a leap day and both changes of
// daylight saving time use the same local month boundaries.
inline int gardenDay(uint32_t epoch, uint32_t localSeconds) {
  if(epoch<1700000000U || localSeconds>=86400) return 172;
  int d=(epoch-localSeconds)/86400;
  for(int year=1970;;year++){
    bool leap=(year%4==0 && (year%100!=0 || year%400==0));
    if(d<365+int(leap))return d+1-int(leap && d>=59);
    d-=365+int(leap);
  }
}
inline Season seasonAt(int day) {
  if(day<60||day>=335)return Winter;
  if(day<152)return Spring;
  return day<244?Summer:Autumn;
}
constexpr int labelWidth=80, labelHeight=16, labelBytes=labelWidth*labelHeight/8;
constexpr int maxCards=32;
struct Slot {
  int start,end; // Minutes on the local civil clock
  uint8_t label[labelBytes];
  uint32_t begin=0,finish=0; // Exact UTC range, independent of the 12-hour dial
  int activity=Unscheduled;
};

// Latest start wins. If starts tie prefer the shorter task, then the lower ID.
// When a nested task ends, the surrounding task becomes active again.
inline int activityAt(const Slot *slots,int count,uint32_t stamp) {
  const Slot *chosen=nullptr;
  for(int i=0;slots && i<count;i++) {
    const Slot &item=slots[i];
    if(item.activity<=0 || item.activity>Painting || stamp<item.begin || stamp>=item.finish)continue;
    if(!chosen || item.begin>chosen->begin || (item.begin==chosen->begin &&
       (item.finish<chosen->finish || (item.finish==chosen->finish && item.activity<chosen->activity))))
      chosen=&item;
  }
  return chosen?chosen->activity:Unscheduled;
}
struct Scene {
  float time = 0;          // seconds since boot
  float minute = 720;      // local solar scene, local civil time
  int day = 172;            // local garden day, 1..365
  int rise = 420, set = 1020;
  int weather = Clear;
  int wind = 0;            // mph
  int action = Idle;
  int activity = Unscheduled;
  float activityAmount = 0;
  float age = 0;           // time since gesture
  int phase = Off;
  float remaining = 1;     // fraction
  float timerAmount = 0;   // 0..1 entrance
  bool thirsty=false;
  int flowers=0;
  int page=Home;
  int seconds=1500;
  float dialAmount=0;
  int half=-1; // -1 follows the clock
  int count=0;
  const Slot *slots=nullptr;
  float signAmount = 0;
  const uint8_t *sign = nullptr;
};

int hitSlot(const Scene &scene,int x,int y);
void render(uint16_t *pixels, int width, const Scene &scene);
}
