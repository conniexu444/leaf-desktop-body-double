#include <initializer_list>
#include "../Leaf/Pet.h"
#include "../Leaf/Gesture.h"
#include <cassert>
#include <sys/mman.h>
#include <unistd.h>
#include <algorithm>
#include <cstdio>
using namespace Leaf;
int main(){
  Finger f;
  for(int sign : {-1,1}) {
    int x=120;
    assert(f.sample(0,true,x,120,0)==None);
    assert(f.sample(33,true,x+sign*16,118,0)==None);
    assert(f.sample(66,true,x+sign*42,124,0)==(sign<0?SwipeLeft:SwipeRight));
    assert(f.sample(110,true,x+sign*50,120,0)==None);
    assert(f.sample(200,false,0,0,0)==None);
    Pet p;
    p.swipe(sign);assert(p.scene.page==Countdown);
    p.tap();assert(p.scene.phase==Running&&p.left==1500000);
    p.tick(100);p.swipe(sign);assert(p.scene.page==Schedule);
    p.tick(600);p.swipe(-sign);assert(p.scene.page==Countdown);
    p.tap();assert(p.scene.phase==Paused&&p.left==1499400);
    p.swipe(-sign);assert(p.scene.page==Home);
    p.tick(5000);assert(p.left==1499400);
    p.swipe(sign);p.tap();p.tick(5000+1499400);assert(p.scene.phase==Finished);
    p.tick(1600000);assert(p.scene.phase==Off);
  }
  assert(f.sample(500,true,5,5,0)==None);
  assert(f.sample(1850,true,6,5,0)==Hold);
  assert(f.sample(1950,false,0,0,0)==None);
  assert(f.sample(2000,true,120,120,0)==None);
  assert(f.sample(2090,false,0,0,0)==Tap);
  assert(f.sample(2200,true,120,120,1)==None);
  assert(f.sample(2300,true,120,70,1)==SwipeLeft);
  Pet p;p.now=p.last=0xffffff00U;p.start(1);p.tick(0x2e8);assert(p.scene.phase==Finished);
  Slot slots[]={{780,960,{}},{960,1080,{}},{845,905,{}}};
  Scene s;s.slots=slots;s.count=3;s.minute=900;
  assert(hitSlot(s,120,120)==-1);
  assert(hitSlot(s,120,18)==-1);
  assert(hitSlot(s,162,120)==0);
  assert(hitSlot(s,199,120)==2);
  assert(hitSlot(s,148,180)==1);
  s.half=0;assert(hitSlot(s,199,120)==-1);
  const int page=getpagesize();
  const int block=((360*240*2+page-1)/page)*page;
  auto map=(uint8_t*)mmap(nullptr,block+2*page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
  assert(map!=MAP_FAILED);
  assert(mprotect(map,page,PROT_NONE)==0);
  assert(mprotect(map+page+block,page,PROT_NONE)==0);
  unsigned char card[signBytes];std::fill_n(card,signBytes,255);
  s.sign=card;
  for(int i=0;i<2400;i++){
    s.weather=i%7;s.minute=i%1440;s.time=i*.29f;s.action=i%(BreakTime+1);s.age=i*.03f;
    s.day=i%365+1;s.thirsty=i%17==0;s.flowers=i%16;s.wind=i%37;
    s.dialAmount=i%3==1?1.f:0.f;s.timerAmount=i%3==2?1.f:0.f;
    s.remaining=(i%200)/200.f;s.seconds=i*36;
    s.signAmount=(i%11)*.1f;
    int width=i%2?240:360;
    int bytes=width*240*2;
    auto base=map+page;
    auto start=base+(i%4<2?0:block-bytes);
    std::fill_n(base,block,0x5a);
    render(reinterpret_cast<uint16_t*>(start),width,s);
    for(auto c=base;c<start;c++)assert(*c==0x5a);
    for(auto c=start+bytes;c<base+block;c++)assert(*c==0x5a);
  }
  munmap(map,block+2*page);
  puts("Passed guarded framebuffer, gesture, clock overlap, rollover and 2,400 mixed frame tests.");
}
