#pragma once
#include <stdint.h>

namespace Leaf {
// A day is indexed by the UTC timestamp of local midnight. This avoids
// relying on the timezone of the phone or a continuously connected Mac.
struct Routine {
  uint32_t period=60, open=9, close=20;
  uint32_t due=0,day=0,flowers=0;
  bool waiting=false;

  uint32_t settings() const {return period*10000+open*100+close;}
  bool configure(uint32_t value) {
    uint32_t minutes=value/10000,from=value/100%100,to=value%100;
    if((minutes!=0&&minutes!=15&&minutes!=30&&minutes!=45&&minutes!=60&&minutes!=90&&minutes!=120)
       ||from>=to||to>24)return false;
    open=from;close=to;period=minutes;due=0;
    // An existing reminder needs its own acknowledgement, even after hours.
    return true;
  }

  void schedule(uint32_t utc,uint32_t local) {
    due=0;
    if(!period||utc<1700000000)return;
    uint32_t midnight=utc-local;
    if(local<open*3600)due=midnight+open*3600;
    else if(local+period*60>=close*3600)due=midnight+86400+open*3600;
    else due=utc+period*60;
  }
  void sync(uint32_t utc,uint32_t local) {
    if(utc<1700000000||local>=86400)return;
    uint32_t midnight=utc-local;
    uint32_t date=midnight/86400;
    if(day&&date!=day)flowers=0;
    day=date;
    if(!period||waiting)return;
    if(!due||due<midnight||due>midnight+172800)schedule(utc,local);
    if(local<open*3600){due=midnight+open*3600;return;}
    if(local>=close*3600){due=midnight+86400+open*3600;return;}
    if(utc>=due){waiting=true;due=0;}
  }
  bool acknowledge(uint32_t utc,uint32_t local) {
    if(!waiting)return false;
    waiting=false;schedule(utc,local);return true;
  }
};
} // namespace Leaf
