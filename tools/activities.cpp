// Sample the production renderer, with a round bezel for the ESP32 preview.
// The widget catalog uses the full square, without a circular crop.
#include "../Leaf/Scene.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace Leaf;
static uint16_t pixels[240*240];
constexpr int days[]={351,95,188,286};
constexpr int moments[]={1270,425,530,720,905,1015};
constexpr float poses[]={1.6f,4.01f,2.29f,1.2f,1.6f,1.79f,1.52f,3.4f,1.8f,.94f,1.2f};

void emit(const Scene &s,bool round) {
  render(pixels,240,s);
  if(round)for(int y=0;y<240;y++)for(int x=0;x<240;x++)
    if((x-119.5f)*(x-119.5f)+(y-119.5f)*(y-119.5f)>14400)pixels[x+y*240]=0xfffd;
  fwrite(pixels,2,240*240,stdout);
}

int main(int argc,char **argv) {
  Scene s;
  if(argc>1 && !strcmp(argv[1],"catalog")){
    for(int day:days)for(int minute:moments)for(int w=Clear;w<=Storm;w++)for(int k=Unscheduled;k<=Painting;k++){
      s.day=day;s.minute=minute;s.weather=w;s.activity=k;s.time=poses[k];
      s.activityAmount=k?1:0;
      if(!k && minute==moments[0])s.time=24.8f;
      emit(s,false);
    }
    return 0;
  }
  int task=argc>1?atoi(argv[1]):0;
  bool movie=argc>1 && !strcmp(argv[1],"reel");
  constexpr int frames=198;
  const int periods[]={720,560,835,943,720,432,785,1010,1232,958,670};
  const int season[]={1,0,2,3,0,1,2,3,0,1,2};
  const int weather[]={Clear,Fair,Clear,Cloudy,Clear,Clear,Fair,Clear,Clear,Clear,Clear};
  for(int k=1;k<=Painting;k++){
    if(task&&k!=task)continue;
    s.day=days[season[k]];s.minute=periods[k];s.weather=weather[k];s.activity=k;
    for(int f=0;f<(movie?frames:task?16:1);f++){
      s.time=movie?f/30.f:task?f*.4f:poses[k];
      float a=movie?(f<16?f/16.f:f>=frames-10?(frames-f)/10.f:1.f):1.f;
      s.activityAmount=a*a*(3-2*a);
      emit(s,true);
    }
  }
}
