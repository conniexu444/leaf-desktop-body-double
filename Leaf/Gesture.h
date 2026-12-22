#pragma once
#include <stdint.h>

namespace Leaf {
enum Gesture { None,Tap,SwipeLeft,SwipeRight,Hold };
struct Finger {
  int x=0,y=0,x0=0,y0=0;
  uint32_t downAt=0,lastSeen=0;
  bool pressed=false,handled=false;
  Gesture sample(uint32_t now,bool down,int px,int py,int rotation) {
    if(down&&px>=0&&px<240&&py>=0&&py<240){
      for(int i=0;i<rotation;i++){int t=px;px=py;py=239-t;}
      x=px;y=py;lastSeen=now;
      if(!pressed){pressed=true;handled=false;downAt=now;x0=x;y0=y;}
      int dx=x-x0,dy=y-y0;
      int distance=dx*dx+dy*dy;
      if(!handled&&dx*dx>dy*dy&&dx*dx>=32*32){
        handled=true;
        return dx<0?SwipeLeft:SwipeRight;
      }
      if(!handled&&distance<20*20&&now-downAt>=1300){
        handled=true;return Hold;
      }
    }else if(pressed&&now-lastSeen>75){
      pressed=false;
      if(!handled&&(x-x0)*(x-x0)+(y-y0)*(y-y0)<26*26)return Tap;
    }
    return None;
  }
};
} // namespace Leaf
