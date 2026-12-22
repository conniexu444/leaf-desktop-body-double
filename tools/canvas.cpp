#include "../Leaf/Scene.h"
constexpr int width=360;
static uint16_t pixels[240*width];
static Leaf::Slot slots[Leaf::maxCards];
extern "C" void slot(int i,int start,int end){
  if(i<0||i>=Leaf::maxCards)return;
  slots[i].start=start;slots[i].end=end;
}
extern "C" uint16_t* draw(float time,float minute,int rise,int set,int weather,int wind,
                         int action,float age,int phase,float remaining,float amount,
                         int seconds,float dial,int half,int count,int thirsty,int flowers,
                         uint32_t epoch,uint32_t localSeconds,int activity,float activityAmount) {
  Leaf::Scene s;
  s.day=Leaf::gardenDay(epoch,localSeconds);
  s.time=time;s.minute=minute;s.rise=rise;s.set=set;s.weather=weather;s.wind=wind;
  if(activity>0 && activity<=Leaf::Painting) {
    s.activity=activity;s.activityAmount=activityAmount;
  }
  s.action=action;s.age=age;s.phase=phase;s.remaining=remaining;s.timerAmount=amount;
  s.thirsty=thirsty;s.flowers=flowers;
  s.seconds=seconds;s.dialAmount=dial;s.half=half;
  s.count=count>=0&&count<=Leaf::maxCards?count:0;s.slots=slots;
  Leaf::render(pixels,width,s);
  return pixels;
}
