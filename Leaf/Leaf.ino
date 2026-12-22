// Waveshare ESP32-S3-Touch-LCD-1.28, CH343 UART, 2 MB QSPI PSRAM
#include <Arduino.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include <qrcode.h>
#include "Pet.h"
#include "Direct.h"
#include <Preferences.h>
#include "Gesture.h"

namespace Desk {
using namespace Leaf;
constexpr int width=240;
TFT_eSPI display;
uint16_t *frame;
Pet pet;
void event(const char *what);
Preferences prefs;
Routine saved;
uint32_t savedBreaks=920;
bool persistent=false;
void maintainRoutine(){
  const auto &r=pet.routine;
  if(!persistent)return;
  if(savedBreaks!=pet.breaks.settings()){
    if(prefs.putUInt("breaks",pet.breaks.settings())==sizeof(uint32_t))savedBreaks=pet.breaks.settings();
    else {event("break.write_failed");persistent=false;}
  }
  if(r.waiting!=saved.waiting)event(r.waiting?"drink.due":"drink.confirmed");
  if(r.waiting!=saved.waiting || r.due!=saved.due || r.settings()!=saved.settings() ||
     r.flowers!=saved.flowers || r.day!=saved.day) {
    if(prefs.putBytes("routine1",&r,sizeof r)==sizeof r)saved=r;
    else {event("routine.write_failed");persistent=false;}
  }
}
uint32_t qrSince,lastHost=0,weatherAt=0;
int temperature=-999,rotation=0;
Finger finger;
bool pairing=false;
Slot *slots,*preparing;
void dispatch(Gesture gesture,int x,int y);
char pairURL[124]={};
int brightness=82;
uint32_t lastFrame=0,firstFrame=0;
unsigned frameCount=0;
struct Meeting { uint32_t at,until,key; uint8_t mask[signBytes]; };
Meeting *plan=nullptr,*pending=nullptr;
int count=0,prepared=0;
uint32_t seen[maxCards]={};
unsigned nextSeen=0;
void event(const char *what) {Serial.printf("! %lu %s\n",millis(),what);}

void backlight(int percent) {
  ledcWrite(0,percent*255/100);
}
void presentQR(esp_qrcode_handle_t qr) {
  int n=esp_qrcode_get_size(qr),size=164/n,start=(width-size*n)/2;
  display.fillScreen(TFT_WHITE);
  for(int y=0;y<n;y++)for(int x=0;x<n;x++)
    if(esp_qrcode_get_module(qr,x,y))display.fillRect(start+x*size,start+y*size,size,size,0x0924);
}
bool pair() {
  const char *code=Direct::active()?Direct::code():pairURL;
  if(!code[0])return false;
  esp_qrcode_config_t cfg={presentQR,7,ESP_QRCODE_ECC_MED};
  if(esp_qrcode_generate(&cfg,code)!=ESP_OK)return false;
  qrSince=millis();pairing=true;backlight(100);event("pair.open");
  return true;
}
void closeQR() {
  if(!pairing)return;
  pairing=false;backlight(brightness);event("pair.closed");
}

void serviceMeetings() {
  if(pet.showing)return;
  for(int i=0;i<count;i++) {
    auto &m=plan[i];
    if(pet.epoch<m.at||pet.epoch>=m.until||!m.key)continue;
    bool duplicate=false;
    for(auto key:seen)if(key==m.key)duplicate=true;
    if(duplicate)continue;
    seen[nextSeen++%maxCards]=m.key;
    pet.notify(m.mask,min(30000UL,(unsigned long)(m.until-pet.epoch)*1000));
    closeQR();
    event("meeting.show");return;
  }
}
int digit(char v) {
  if(v>='0'&&v<='9')return v-'0';
  if(v>='a'&&v<='f')return 10+v-'a';
  return -1;
}
bool unpack(const char *text,uint8_t *data,int length=signBytes) {
  if(!text||strlen(text)!=2*length)return false;
  for(int i=0;i<length;i++){
    int hi=digit(text[2*i]),lo=digit(text[2*i+1]);
    if(hi<0||lo<0)return false;
    data[i]=(hi<<4)|lo;
  }
  return true;
}
uint32_t number(char *&rest) {
  if(!rest||!*rest)return UINT32_MAX;
  auto v=strtok_r(nullptr," ",&rest);
  return v?strtoul(v,nullptr,10):UINT32_MAX;
}

bool execute(const char *op,char *args) {
  if(!op)return false;
  if(!strcmp(op,"direct")){
    if(!Direct::start())return false;
    return pair();
  }
  if(!strcmp(op,"check")){Direct::selfTest();return Direct::active();}
  if(!strcmp(op,"radiooff")){if(Direct::active())Direct::stop();closeQR();return true;}
  lastHost=millis();
  if(!strcmp(op,"status"))return true;
  if(!strcmp(op,"next")||!strcmp(op,"prev")){
    dispatch(op[0]=='n'?SwipeRight:SwipeLeft,0,0);return true;
  }
  if(!strcmp(op,"tap")){pet.tap();return true;}
  if(!strcmp(op,"half")){pet.flipHalf();return true;}
  if(!strcmp(op,"page")){
    auto target=number(args);if(target>2)return false;
    pet.page(target);closeQR();return true;
  }
  if(!strcmp(op,"point")){
    uint32_t x=number(args),y=number(args);
    if(x>=240||y>=240)return false;
    dispatch(Tap,x,y);return true;
  }
  if(!strcmp(op,"url")){
    if(!args||strncmp(args,"http://",7)||strlen(args)>=sizeof pairURL)return false;
    if(strcmp(pairURL,args))closeQR();
    strcpy(pairURL,args);return true;
  }
  if(!strcmp(op,"pair"))return pair();
  if(!strcmp(op,"close")){closeQR();return true;}
  if(!strcmp(op,"clock")){
    uint32_t utc=number(args),sec=number(args),rise=number(args),set=number(args);
    uint32_t sky=number(args),wind=number(args);
    if(sec>=86400||rise>=set||set>1440||sky>Storm||wind>300||utc<1700000000)return false;
    if(Direct::active()){closeQR();Direct::stop();}
    if(pet.scene.weather!=int(sky)||pet.epoch<1700000000)event("sky.synced");
    pet.clock(utc,sec,rise,set,sky,wind,number(args)==1);return true;
  }
  if(!strcmp(op,"light")){
    int pct=number(args);
    if(pct<5||pct>100)return false;
    brightness=pct;if(!pairing)backlight(pct);return true;
  }
  if(!strcmp(op,"rotation")){
    int orientation=number(args);
    if(orientation<0||orientation>3)return false;
    closeQR();rotation=orientation;display.setRotation(orientation);return true;
  }
  if(!strcmp(op,"begin")){prepared=0;return pending!=nullptr;}
  bool extended=!strcmp(op,"event");
  if((extended||!strcmp(op,"card"))&&pending&&prepared<maxCards){
    auto &card=pending[prepared];
    card.at=number(args);card.until=number(args);card.key=number(args);
    auto &slot=preparing[prepared];
    slot.start=number(args);slot.end=number(args);
    if(slot.start<0||slot.end>1440||slot.end<=slot.start||!args||!*args)return false;
    slot.begin=card.until;
    slot.finish=extended?number(args):slot.begin;
    uint32_t kind=extended?number(args):0;
    uint32_t alerts=extended?number(args):1;
    if(kind>Painting || alerts>1 || (extended && slot.finish<=slot.begin))return false;
    slot.activity=kind;
    const char *label=strtok_r(nullptr," ",&args);
    if(!unpack(label,slot.label,labelBytes))return false;
    if(card.at>=card.until||!card.key||!unpack(args,card.mask))return false;
    // Retain the detail mask for tapped clock entries even when this
    // calendar was chosen only for activities and doesn't send reminders.
    if(!alerts)card.key=0;
    prepared++;return true;
  }
  if(!strcmp(op,"commit")&&pending){
    if(number(args)!=uint32_t(prepared))return false;
    auto previous=plan;plan=pending;pending=previous;
    auto old=slots;slots=preparing;preparing=old;
    count=prepared;prepared=0;
    pet.scene.slots=slots;pet.scene.count=count;
    if(!count)pet.showing=0;
    event("calendar.updated");return true;
  }
  if(!strcmp(op,"test")){
    static uint8_t mask[signBytes];
    if(!unpack(args,mask))return false;
    closeQR();pet.notify(mask,12000);event("meeting.test");return true;
  }
  if(!strcmp(op,"dismiss")){pet.showing=0;return true;}
  if(!strcmp(op,"act")){
    uint32_t id=number(args);if(id>Nap)return false;
    if(pet.routine.waiting)return false;
    closeQR();pet.page(Home);pet.act(id);event("pet.action");return true;
  }
  if(!strcmp(op,"try"))return pet.preview(number(args));
  if(!strcmp(op,"endBreak")){pet.endBreak();return true;}
  if(!strcmp(op,"breaks"))return pet.setBreaks(number(args));
  if(!strcmp(op,"water"))return pet.water(number(args));
  if(!strcmp(op,"drink"))return pet.drink();
  if(!strcmp(op,"remind")){closeQR();pet.remind();return true;}
  if(!strcmp(op,"special")){closeQR();return pet.special(number(args));}
  // USB-only recovery of a paused countdown after a firmware update.
  if(!strcmp(op,"restorePaused")){
    uint32_t total=number(args),left=number(args);
    if(pet.scene.phase!=Off || !total || total>86400000 || total%1000 || !left || left>total)return false;
    pet.preset=total/1000;pet.total=total;pet.left=left;
    pet.scene.phase=Paused;return true;
  }
  if(!strcmp(op,"start")){
    if(!pet.start(number(args)))return false;
    closeQR();event("timer.start");return true;
  }
  if(!strcmp(op,"pause")&&pet.scene.phase==Running){pet.toggle();event("timer.pause");return true;}
  if(!strcmp(op,"resume")&&pet.scene.phase==Paused){pet.toggle();event("timer.resume");return true;}
  if(!strcmp(op,"stop")){pet.stop();event("timer.stop");return true;}
  return false;
}

void serialIn() {
  static char line[2800];
  static int length=0;
  static bool skip=false;
  while(Serial.available()) {
    int ch=Serial.read();
    if(ch=='\r')continue;
    if(ch!='\n'){
      if(length+1<(int)sizeof line)line[length++]=ch;
      else skip=true;
      continue;
    }
    line[length]=0;
    length=0;
    if(skip||line[0]!='@'){skip=false;continue;}
    char *rest=nullptr;
    auto seq=strtok_r(line+1," ",&rest);
    if(!seq)continue;
    auto op=strtok_r(nullptr," ",&rest);
    bool ok=execute(op,rest);
    Serial.printf("=%lu %u %lu %d %lu %lu %d %lu %u %u %d %lu %d %d %lu %lu %lu %u %lu %d %lu %lu\n",strtoul(seq,nullptr,10),ok,
       pet.now,pet.scene.phase,pet.total,pet.left,pet.scene.action,pet.now-pet.actionStart,
       pet.showing>0,pairing,count,frameCount,pet.scene.page,pet.scene.half,pet.preset,
       pet.routine.settings(),pet.routine.due,pet.routine.waiting,pet.routine.flowers,pet.scene.activity,pet.breaks.settings(),pet.breaks.due);
  }
}

void dispatch(Gesture gesture,int x,int y){
  if(gesture==Hold){
    if(pairing)closeQR();
    else if((!pairURL[0]||millis()-lastHost>18000)&&!Direct::active()) {
      if(Direct::start()){event("direct.ready");pair();}
      else event("direct.error");
    } else pair();
  }else if(gesture==Tap){
    if(pairing)closeQR();
    else if(pet.scene.action==BreakTime)pet.tap();
    else if(pet.routine.waiting) {
      if(x>=33&&x<=207&&y>=39&&y<=110)pet.drink();
    }
    else if(pet.scene.page==Schedule&&!pet.showing){
      int id=hitSlot(pet.scene,x,y);
      if(id>=0 && id<count)pet.notify(plan[id].mask,9000);
      else pet.flipHalf();
    }else pet.tap();
    event("touch.tap");
  }else if(gesture==SwipeLeft||gesture==SwipeRight){
    closeQR();pet.swipe(gesture==SwipeLeft?-1:1);
    event(gesture==SwipeLeft?"touch.left":"touch.right");
  }
}

void touch() {
  Wire.beginTransmission(0x15);Wire.write(2);
  bool ok=Wire.endTransmission(false)==0&&Wire.requestFrom(0x15,5)==5;
  bool down=false;
  int x=0,y=0;
  if(ok){
    down=Wire.read()==1;
    x=(Wire.read()&15)<<8;x|=Wire.read();
    y=(Wire.read()&15)<<8;y|=Wire.read();
  }
  auto gesture=finger.sample(millis(),down,x,y,rotation);
  if(gesture!=None)dispatch(gesture,finger.x,finger.y);
}

void serviceDirect() {
  if(!Direct::active())return;
  static uint32_t lastCheck=0;
  if(millis()-lastCheck>300){
    lastCheck=millis();
    if(Direct::changed())pair();
  }
  Direct::Request req;
  if(!Direct::receive(req))return;
  auto &s=pet.scene;
  bool ok=true;
  int v=req.value;
  const char *op=req.action;
  if(!strcmp(op,"status")){}
  else if(!strcmp(op,"close"))closeQR();
  else if(!strcmp(op,"try"))ok=pet.preview(v);
  else if(!strcmp(op,"endBreak"))pet.endBreak();
  else if(!strcmp(op,"breaks"))ok=pet.setBreaks(v);
  else if(!strcmp(op,"water"))ok=pet.water(v);
  else if(!strcmp(op,"drink"))ok=pet.drink();
  else if(!strcmp(op,"remind"))pet.remind();
  else if(!strcmp(op,"special"))ok=pet.special(v);
  else if(!strcmp(op,"act")&&v>=0&&v<=Nap&&!pet.routine.waiting){pet.page(Home);pet.act(v);}
  else if(!strcmp(op,"start")&&v>0&&v<=86400)pet.start(v);
  else if(!strcmp(op,"pause")&&s.phase==Running)pet.toggle();
  else if(!strcmp(op,"resume")&&s.phase==Paused)pet.toggle();
  else if(!strcmp(op,"stop"))pet.stop();
  else if(!strcmp(op,"swipe")&&(v==-1||v==1))pet.swipe(v);
  else if(!strcmp(op,"page")&&v>=0&&v<=2)pet.page(v);
  else if(!strcmp(op,"half"))pet.flipHalf();
  else if(!strcmp(op,"tap"))pet.tap();
  else if(!strcmp(op,"light")&&v>=5&&v<=100){brightness=v;backlight(v);}
  else if(!strcmp(op,"rotation")&&v>=0&&v<=3){rotation=v;display.setRotation(v);}
  else if(!strcmp(op,"sync")&&req.epoch>1700000000&&req.sec>=0&&req.sec<86400){
    if(req.rise>=0&&req.set>req.rise&&req.set<1440&&req.weather>=0&&req.weather<=Storm&&req.wind>=0&&req.wind<300){
      pet.clock(req.epoch,req.sec,req.rise,req.set,req.weather,req.wind,req.east==1);
      temperature=req.temp;weatherAt=millis();
    }else pet.clock(req.epoch,req.sec,s.rise,s.set,s.weather,s.wind,req.east==1);
  }else ok=false;
  if(!ok){Direct::reply("");return;}
  char json[640];
  snprintf(json,sizeof json,
    "{\"direct\":true,\"local\":false,\"brightness\":%d,\"rotation\":%d,"
    "\"sky\":{\"east\":%d,\"epoch\":%lu,\"sec\":%d,\"rise\":%d,\"set\":%d,\"weather\":%d,\"wind\":%d,\"temp\":%d,\"fresh\":%d},"
    "\"calendar\":{\"enabled\":false},\"board\":{\"connected\":true,\"ms\":%lu,\"phase\":%d,\"total\":%lu,"
    "\"left\":%lu,\"action\":%d,\"age\":%lu,\"pairing\":%d,\"page\":%d,\"half\":%d,\"preset\":%lu,\"water\":%lu,\"due\":%lu,\"thirsty\":%u,\"flowers\":%lu,\"activity\":%d,\"breaks\":%lu,\"breakDue\":%lu}}",
    brightness,rotation,int(pet.eastOfUTC),pet.epoch,pet.localSeconds,s.rise,s.set,s.weather,s.wind,temperature,
    millis()-weatherAt<1800000,pet.now,s.phase,pet.total,pet.left,s.action,
    pet.now-pet.actionStart,pairing,s.page,s.half,pet.preset,
    pet.routine.settings(),pet.routine.due,pet.routine.waiting,pet.routine.flowers,s.activity,pet.breaks.settings(),pet.breaks.due);
  Direct::reply(json);
}
void init() {
  Serial.setRxBufferSize(6144);
  Serial.begin(115200);
  Wire.begin(6,7,400000);
  pinMode(13,OUTPUT);digitalWrite(13,LOW);delay(8);digitalWrite(13,HIGH);
  display.init();display.setSwapBytes(true);display.fillScreen(TFT_BLACK);
  ledcSetup(0,8000,8);ledcAttachPin(2,0);backlight(brightness);
  Wire.beginTransmission(0x15);Wire.write(0xfe);Wire.write(1);
  event(Wire.endTransmission()==0?"touch.ready":"touch.idle");
  frame=(uint16_t*)ps_malloc(width*width*2);
  if(!frame)frame=(uint16_t*)malloc(width*width*2);
  if(!frame){event("display.memory_error");return;}
  slots=(Slot*)ps_calloc(maxCards,sizeof(Slot));
  preparing=(Slot*)ps_calloc(maxCards,sizeof(Slot));
  plan=(Meeting*)ps_calloc(maxCards,sizeof(Meeting));
  pending=(Meeting*)ps_calloc(maxCards,sizeof(Meeting));
  if(!plan||!pending||!slots||!preparing){pending=nullptr;event("calendar.memory_error");}
  persistent=prefs.begin("leaf",false);
  if(persistent&&prefs.getBytesLength("routine1")==sizeof(Routine)){
    Routine r;
    if(prefs.getBytes("routine1",&r,sizeof r)==sizeof r && pet.routine.configure(r.settings()))
      saved=pet.routine=r;
  }
  if(persistent && pet.setBreaks(prefs.getUInt("breaks",920)))savedBreaks=pet.breaks.settings();
  event("leaf.ready");
}
void run() {
  uint32_t ms=millis();
  int phase=pet.scene.phase;
  auto previous=pet.localSeconds;
  int activity=pet.scene.activity;
  bool wasBreak=pet.scene.action==BreakTime;
  pet.tick(ms,pairing);
  if(wasBreak!=(pet.scene.action==BreakTime))event(wasBreak?"break.end":"break.start");
  if(activity!=pet.scene.activity)event("activity.changed");
  if(previous>86300 && pet.localSeconds<60){count=0;pet.scene.count=0;}
  if(phase!=Finished&&pet.scene.phase==Finished){closeQR();event("timer.finished");}
  serialIn();
  serviceDirect();
  static uint32_t lastRead=0;
  if(ms-lastRead>=18){lastRead=ms;touch();}
  if(pairing&&millis()-qrSince>=60000)closeQR();
  serviceMeetings();
  maintainRoutine();
  if(frame && !pairing && ms-lastFrame>=33){
    lastFrame=ms;
    render(frame,width,pet.scene);
    display.pushImage(0,0,width,width,frame);
    if(!frameCount)firstFrame=ms;
    if(++frameCount==61)Serial.printf("! %lu render.60frames %lu ms\n",ms,ms-firstFrame);
  }
  delay(1);
}
} // namespace Desk

void setup(){Desk::init();}
void loop(){Desk::run();}
