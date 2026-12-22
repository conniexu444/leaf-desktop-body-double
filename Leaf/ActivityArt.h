// Included inside Scene.cpp's private namespace. Leaf has two legs and no
// arms. Use the existing feet, posture, gaze and sprout for every activity.
constexpr Color plum=0x3a3954, metal=0x888eb0, coral=0xfa7869, peach=0xffb48c;
constexpr Color biscuit=0xf4cd88, paper=0xfff6d6, mint=0xc6f7b6;
void sproutMark(Canvas c,int x,int y,Color color){
  c.box(x-1,y,3,6,color);
  c.box(x-6,y-4,5,4,color);c.box(x-4,y-2,4,4,color);
  c.box(x+2,y-5,5,4,color);c.box(x,y-3,5,4,color);
}
void steam(Canvas c,int x,int y,float time,int n=2){
  for(int i=0;i<n;i++) {
    float f=cycle(.52f*time+i*.39f,1);
    if(f<.06f||f>.94f)continue;
    for(int j=0;j<3;j++){
      int u=x+(i*8-(n-1)*4)+roundPx(2*sinf(f*7+j));
      int v=y-roundPx(f*18)-j*3;
      c.box(u,v,2,4,j?0xfff7de:0xffdbb2);
    }
  }
}
void band(Canvas c,const Pose &p,float amount) {
  // Follow the round forehead, with the knot tucked to one side.
  float v=-27.6f-(1-amount)*7;
  p.rect(c,-17,v+1,34,4,ink);
  p.rect(c,-14,v,28,4,ink);
  p.rect(c,-16,v+2,32,2,coral);
  p.rect(c,-14,v+1,28,2,coral);
  p.rect(c,-12,v+1,8,1,peach);
  p.rect(c,6,v+1,2,2,cream);
  p.rect(c,10,v+1,1,2,cream);
  p.rect(c,-20,v+1,5,5,ink);p.rect(c,-19,v+2,3,3,coral);
  p.rect(c,-21,v+5,5,2,ink);p.rect(c,-21,v+5,4,1,peach);
}

int barHeight(const Scene &s,const Pose &p) {
  return p.y(-25)+roundPx((1-activityBlend(s))*155);
}
void activityBehind(Canvas c,const Scene &s,const Pose &p) {
  int x=p.cx,y=p.ground,down=roundPx(88*(1-activityBlend(s)));
  if(s.activity==Lifting) {
    int bar=barHeight(s,p);
    // The padded middle of the bar rests across Leaf's back.
    c.box(x-103,bar-4,206,9,plum);
    c.box(x-101,bar-2,202,5,metal);
    c.box(x-101,bar-2,202,2,0xe2f6ff);
    for(int sign=-1;sign<=1;sign+=2){
      for(int j=0;j<2;j++){
        int u=x+sign*(82+12*j);
        int h=j?15:23;
        c.panel(u-7,bar-h,14,h*2,plum,2);
        c.panel(u-4,bar-h+3,8,h*2-6,j?0x746497:0x7261a6,1);
        c.box(u-4,bar-h+4,8,5,0xc5b4ef);
        c.box(u-4,bar-h+10,3,h,0x8d7bcc);
        c.box(u-3,bar+h-10,7,6,0x514d75);
      }
      c.box(x+sign*75-3,bar-8,6,16,plum);
      c.box(x+sign*75-1,bar-6,3,11,coral);
    }
  } else if(s.activity==OutWalking) {
    int u=x-(p.turn<0?-1:1)*roundPx(53*p.scale);
    int v=p.y(-17)+down;
    c.panel(u-18,v-23,36,49,ink,4);c.panel(u-15,v-20,30,43,0xb06548,3);
    c.panel(u-15,v-20,30,28,0xf19b54,3);c.box(u-10,v-17,18,4,biscuit);
    c.panel(u-15,v+3,30,17,ink,2);c.panel(u-12,v+6,24,11,0xe9904c,1);
    c.box(u-6,v+6,10,3,paper);
  } else if(s.activity==Meditating) {
    c.oval(x,y+6+down,69,12,plum);
    c.oval(x,y+4+down,66,10,0xab89d1);
    c.oval(x,y+2+down,63,9,0xdec2f6);
    c.oval(x,y+1+down,46,5,0xa079c1);
  } else if(s.activity==Sleeping) {
    c.panel(x-67,y-35+down,134,46,plum,6);
    c.panel(x-64,y-32+down,128,40,0xbaa7e0,5);
    c.panel(x-60,y-32+down,120,36,0xe0d6ff,5);
  }
}

void workTable(Canvas c,const Pose &p,float t,int down){
  int x=p.cx+9, y=p.ground+down;
  c.panel(p.cx-67,y-8,134,12,ink,2);
  c.box(p.cx-64,y-6,128,5,biscuit);c.box(p.cx-62,y-1,124,3,0xb97659);
  // A tiny clay cup beside the laptop.
  int cup=x-61;
  c.panel(cup-15,y-23,19,14,plum,2);c.panel(cup-12,y-20,10,8,peach,1);
  c.panel(cup-9,y-28,20,22,plum,2);
  c.panel(cup-6,y-25,14,17,coral,1);c.box(cup-6,y-23,14,3,cream);
  c.box(cup-4,y-19,3,6,peach);steam(c,cup,y-30,t,1);
  c.panel(x-36,y-37,72,33,plum,2);
  c.panel(x-33,y-34,66,28,0xa1a0c9,1);
  c.box(x-32,y-34,64,2,0xf5efff);c.box(x-33,y-32,3,23,0xd4d9fb);
  for(int j=0;j<11;j++)c.box(x-29+j*2,y-31,2,22-2*j,0xbabdea);
  c.box(x-32,y-9,64,3,0x7c729e);
  sproutMark(c,x,y-20,plum);sproutMark(c,x,y-21,cream);
  c.panel(x-42,y-7,84,8,plum,1);
  c.box(x-39,y-5,78,3,0xdce1f7);c.box(x-9,y-5,18,2,metal);
  c.box(x+32,y-5,4,2,cycle(t,2)<1?mint:0x8ec299);

  // A thought bubble fills with dots, then a check appears as Leaf smiles.
  float f=cycle(t,6);
  if(down>10 || f<.5f || f>5.1f)return;
  int u=p.cx+73,v=p.y(-29)-roundPx(5*taskDone(t));
  c.oval(u-15,v+17,4,4,plum,1);c.oval(u-15,v+17,2,2,paper,1);
  if(f<.72f||f>4.92f)return;
  c.panel(u-20,v-14,40,28,plum,4);c.panel(u-17,v-11,34,22,paper,3);
  if(f<3.45f){
    for(int i=0;i<3;i++){
      int h=roundPx(4*curve(.04f,.23f,.48f,cycle(f-i*.18f,1)));
      c.box(u-11+9*i,v-h,5,5,h?0x397f61:0x8076ad);
    }
  }else{
    int length=roundPx(15*ease(3.45f,3.87f,f));
    for(int j=0;j<length;j++)c.box(u-9+j,v-2+(j<5?j:10-j),4,4,0x298553);
    if(f>3.84f&&f<4.55f)c.sparkle(u+15,v-11,roundPx(7*curve(3.84f,4,4.55f,f)),cream);
  }
}

void workout(Canvas c,const Scene &s,const Pose &p) {
  int y=barHeight(s,p);
  if(activityBlend(s)<.5f)return;
  band(c,p,activityBlend(s));
  float effort=cycle(s.time,4.4f);
  if(effort>1.38f&&effort<2.75f){
    int x=p.x(15),v=p.y(-20)+roundPx((effort-1.38f)*18);
    c.oval(x,v,5,6,ink,1);c.oval(x,v,3,4,0x70cffa,1);
    c.box(x-1,v-3,2,3,cream);
  }
  if(effort>2.58f&&effort<3.5f)
    c.sparkle(p.cx-85,y-30,roundPx(7*curve(2.58f,2.9f,3.5f,effort)),cream);
}

void spectacles(Canvas c,const Pose &p,float t){
  int y=p.y(-19);
  c.box(p.cx-7,y-2,14,3,plum);
  for(int side=-1;side<=1;side+=2){
    int x=p.x(side*7);
    c.box(x-10,y-14,20,3,plum);
    c.box(x-10,y+11,20,3,plum);
    for(int edge=-1;edge<=1;edge+=2){
      c.box(x+edge*15-1,y-7,3,14,plum);
      for(int j=0;j<3;j++){
        int u=x+edge*(10+2*j);
        c.box(u-1,y-13+2*j,3,4,plum);
        c.box(u-1,y+9-2*j,3,4,plum);
      }
    }
    c.box(x-9,y-10,5,2,cream);c.box(x-11,y-8,3,3,cream);
    float glint=cycle(t-.12f*side,6);
    if(glint>4.7f && glint<5.6f)
      c.sparkle(x+10,y-10,roundPx(6*curve(4.7f,5.1f,5.6f,glint)),cream);
  }
}

void story(Canvas c,const Pose &p,float t,int down) {
  int x=p.cx,y=p.ground-3+down;
  if(down<20)spectacles(c,p,t);
  float page=cycle(t,6);
  float cursor=x-30+60*readAcross(t);
  for(int side=-1;side<=1;side+=2){
    int edge=x+(side<0?-42:0);
    c.panel(edge,y-32,42,34,plum,2);c.box(edge+3,y-30,36,29,0xb45553);
    c.box(edge+3,y-29,36,26,coral);
    c.box(edge+4,y-31,34,3,biscuit);
    for(int i=0;i<6;i++){
      int a=x+(side<0?-6-i*6:i*6);
      c.box(a,y-31-i,6,27,plum);
      c.box(a,y-29-i,6,23,paper);
      for(int j=0;j<3;j++)if(i>0 && i<5){
        bool reading=page<4.5f && j==int(page/1.5f) && a<=cursor;
        c.box(a,y-25-i+5*j,6,2,reading?0x9d4a45:0xd6a476);
      }
    }
  }
  c.box(x-2,y-31,4,32,plum);
  c.box(x+14,y-14,5,14,0x4b8a78);c.box(x+14,y,2,2,ink);c.box(x+17,y,2,2,ink);
  if(page>4.5f){
    float f=ease(4.5f,6,page);
    float angle=f*pi;
    for(int j=0;j<=16;j++) {
      float k=j/16.f;
      int u=x+roundPx(32*k*sinf(angle+pi/2));
      int v=y-30-roundPx(k*5+6*k*sinf(angle)+3*sinf(pi*k)*sinf(angle));
      c.box(u-1,v,4,26,0xc0906b);c.box(u-1,v+1,4,23,f<.5f?0xffebbb:paper);
      if(j>2&&j<14)for(int line=0;line<3;line++)c.box(u-1,v+5+5*line,4,2,0xe7bf95);
    }
  }
}

void cocoa(Canvas c,const Pose &p,float t,int down) {
  float f=sip(t);
  int x=p.cx,y=p.ground+down;
  c.panel(x+13,y-25,21,20,plum,3);
  c.panel(x+17,y-22,14,14,biscuit,2);
  c.panel(x+18,y-19,10,8,plum,1);
  c.panel(x-20,y-29,42,31,plum,3);
  c.panel(x-17,y-26,36,25,0xea875b,2);
  c.box(x-16,y-25,30,19,peach);c.box(x-14,y-21,3,12,paper);
  c.oval(x+1,y-27,21,6,plum);
  c.oval(x+1,y-27,18,4,paper);c.oval(x+1,y-26,16,3,0x8a4d37,1);
  c.box(x-5,y-27,9,2,0xd69a63);
  c.heart(x+1,y-13,2);
  steam(c,x-15,y-32,t,1);
  // The mug stays on the ground. Leaf bends to the striped straw.
  c.box(x-2,y-40,5,16,plum);
  c.box(x-1,y-39,3,14,cream);
  for(int j=0;j<3;j++)c.box(x-1,y-37+j*5,3,2,coral);
  if(f>.8f&&down<6)c.heart(x+57,y-71-roundPx(9*f),2);
}

void noodles(Canvas c,const Pose &p,float t,int down) {
  int x=p.cx,y=p.ground+down;
  float f=cycle(t,4);
  c.box(x-16,y-4,32,7,plum);c.box(x-13,y-2,26,3,0x69b3c5);
  for(int i=0;i<8;i++){
    int r=32-(i*i/3);
    c.box(x-r,y-22+i*3,2*r,3,plum);
    if(i<7)c.box(x-r+4,y-22+i*3,2*r-8,3,i>3?0x76b2d5:0xb2def1);
  }
  c.oval(x,y-23,33,8,plum);c.oval(x,y-23,30,6,paper);
  c.oval(x,y-22,27,4,0xe59346);c.oval(x-13,y-25,8,5,paper,1);
  c.oval(x-13,y-25,4,3,0xffbc52,1);
  for(int j=0;j<4;j++)c.box(x-5+j*6,y-24-(j%2)*3,4,4,ink);
  // Dip to the broth, draw up three wavy strands, then slurp in the ends.
  if(f>.7f && f<2.2f && down<5){
    int mouth=p.y(-14.7f);
    for(int j=-1;j<=1;j++){
      float eaten=ease(1.58f+.08f*j,2.08f+.08f*j,f);
      int length=roundPx((y-21-mouth)*(1-eaten));
      for(int i=0;i<length;i+=2){
        float k=i/float(length);
        int u=x+j*(2+roundPx(3*k))+roundPx(2*k*sinf(.53f*i+f*13+j));
        c.box(u-2,mouth+i,4,3,0xb86830);
        c.box(u-1,mouth+i,2,3,0xffed96);
      }
    }
  }
  if(bite(t)<.4f)steam(c,x-34,y-27,t,1);
  if(f>2.35f && f<3.65f && down<6){
    float pop=curve(2.35f,2.73f,3.65f,f);
    c.heart(x-53-roundPx(8*pop),y-66-roundPx(21*(f-2.35f)),pop>.4f?2:1);
  }
  for(int i=-1;i<=1;i++)c.box(x+8*i-2,y-13,4,4,paper);
}

void sneakers(Canvas c,const Pose &p,int down) {
  if(down>=30)return;
  band(c,p,1-down/88.f);
  for(int i=0;i<2;i++){
    int dir=p.turn<0?-1:1;
    int u=p.toe[i]+dir*2,y=p.sole[i];
    c.panel(u-13,y-11,26,14,ink,2);
    c.panel(u-10,y-9,20,9,coral,1);
    c.box(u-10,y-3,20,3,paper);
    c.box(u-6,y-8,4,2,cream);c.box(u+2,y-8,4,2,cream);
    if(p.lift[i]>3){
      int q=u-17*dir;
      c.box(q-4,y+3,8,2,biscuit);c.box(q-9*dir,y-2,4,3,paper);
    }
  }
  if(p.step>.1f) {
    int side=p.turn<0?1:-1;
    int u=p.cx+roundPx(side*42*p.scale),v=p.y(-15);
    int edge=p.cx+roundPx(side*52*p.scale);
    for(int k=0;k<6;k++)c.box(edge+((u-edge)*k)/5-5,v-21+k,10,11,ink);
    c.panel(u-5,v-16,10,30,ink,2);
    for(int k=0;k<6;k++)c.box(edge+((u-edge)*k)/5-2,v-18+k,5,5,biscuit);
    c.box(u-2,v-13,5,22,biscuit);
    c.box(u-5,v+4,10,6,plum);c.box(u-3,v+6,6,2,cream);
  }
}

void stillness(Canvas c,const Pose &p,float t,int down) {
  int x=p.cx,y=p.ground+down;
  float f=breathCycle(t);
  for(int side=-1;side<=1;side+=2) {
    float sprig=cycle(t+side*1.2f,4);
    c.sparkle(x+side*(65+roundPx(f*5)),y-17-roundPx(sprig*13),roundPx(5*curve(0,2,4,sprig)),cream);
    c.oval(x+side*9,y-15,8,7,plum);c.oval(x+side*9,y-15,6,5,blush);
    c.box(x+side*5-7,y-11,14,5,ink);c.box(x+side*5-5,y-10,10,2,mint);
  }
  c.oval(x,y-19,7,12,plum);c.oval(x,y-19,5,9,0xffc5ce);c.box(x-2,y-20,4,6,cream);
}

void quilt(Canvas c,const Pose &p,int down) {
  int x=p.cx,y=p.ground+down;
  c.panel(x-61,y-20,122,29,plum,4);c.panel(x-58,y-17,116,23,0x8376b4,3);
  c.box(x-52,y-16,104,15,0xb3a2e0);
  for(int i=-2;i<=2;i++){
    int a=x+i*21;
    c.sparkle(a,y-4+(i%2?2:0),i%2?3:4,i%2?0xf6ecfa:0xffdf83);
  }
  c.panel(x-59,y-22,118,12,plum,2);
  c.panel(x-56,y-20,112,7,0xffeed1,1);c.box(x-51,y-16,102,3,0xe9c7ac);
}

void kitchen(Canvas c,const Pose &p,float t,int down){
  int x=p.cx,y=p.ground+down;
  // White toque beside the stalk and a pot of soup on a little stove.
  if(down<44) {
    int u=x+32,v=p.y(-28)-down;
    c.panel(u-17,v-10,34,17,plum,2);c.box(u-14,v-9,28,13,0xd8dcea);
    for(int i=-1;i<=1;i++)c.oval(u+13*i,v-14-(i==0?5:0),12,12,plum);
    for(int i=-1;i<=1;i++)c.oval(u+13*i,v-14-(i==0?5:0),9,9,0xfffaff);
    c.box(u-14,v-13,28,12,0xfffaff);
    for(int i=-1;i<=1;i++)c.box(u-1+i*9,v-10,2,8,0xe3d9e1);
  }
  c.panel(x-29,y-28,58,26,plum,3);c.panel(x-26,y-25,52,20,paper,2);
  sproutMark(c,x-8,y-15,0x4e9861);
  int u=x+45,v=y-15;
  c.panel(u-24,v+8,48,10,plum,2);c.box(u-21,v+11,42,4,metal);
  c.box(u+10,v+11,6,4,coral);
  c.panel(u-32,v-9,64,8,plum,2);c.box(u-29,v-7,58,3,biscuit);
  c.panel(u-24,v-11,48,22,plum,4);
  c.panel(u-21,v-8,42,16,0xd85143,3);c.box(u-17,v-7,32,11,coral);
  c.box(u-16,v-5,4,7,peach);
  c.oval(u,v-12,25,7,plum,1);c.oval(u,v-12,22,4,0xffcb74,1);
  for(int j=0;j<5;j++){
    int xp=u-16+j*8,yp=v-12-roundPx(3*wave(t*5+j));
    c.oval(xp,yp,4,4,plum,1);c.oval(xp,yp,3,3,j%2?0x8fdb65:coral,1);
    float f=cycle(.62f*t+.38f*j,1);
    if(f<.65f)c.oval(xp,yp-4-roundPx(f*23),3,3,paper,1);
  }
  steam(c,u,v-23,t);
}

void easel(Canvas c,const Pose &p,float t,int down) {
  int x=p.cx+69,y=p.ground+down;
  for(int i=-1;i<=1;i+=2)for(int j=0;j<11;j++){
    int a=x+i*(j+4)-4;
    c.box(a,y-79+j*8,8,10,plum);c.box(a+2,y-76+j*8,4,6,biscuit);
  }
  c.panel(x-5,y-95,10,25,plum,1);c.box(x-2,y-92,4,20,peach);
  c.panel(x-31,y-82,62,67,plum,2);c.box(x-28,y-79,56,61,paper);
  c.box(x-24,y-75,48,44,0x99d7f9);c.oval(x+11,y-64,7,7,0xffe18b);
  c.oval(x-8,y-40,16,10,0x669969);c.oval(x+5,y-36,18,11,0x81c877);
  c.box(x-24,y-31,48,9,0x81c877);
  c.box(x-5,y-57,4,19,0x945e47);c.oval(x-3,y-55,10,10,ink);
  c.oval(x-3,y-56,8,8,0x6ac060);c.oval(x-6,y-58,4,4,mint);
  c.box(x-32,y-17,64,8,plum);c.box(x-29,y-15,58,3,biscuit);
  // Leaf holds the brush in its mouth. The handle pivots around the smile.
  if(down<10){
    int mouth=p.x(p.gaze),base=p.y(-14.5f);
    float angle=.24f*sinf(t*2.4f);
    for(int pass=0;pass<2;pass++)for(int j=0;j<24;j++){
      int u=mouth+roundPx(2*j*sinf(pi/2+angle)),v=base+roundPx(2*j*sinf(angle));
      if(pass==0)c.box(u-3,v-3,6,6,plum);
      else c.box(u-2,v-1,4,3,j>18?paper:biscuit);
    }
    int tip=mouth+roundPx(49*sinf(pi/2+angle)),h=base+roundPx(49*sinf(angle));
    c.oval(tip,h,5,6,plum);c.oval(tip,h,3,4,coral);
  }
  int a=p.cx-14;
  c.oval(a,y-16,24,14,plum);c.oval(a,y-16,21,11,biscuit);
  c.oval(a-10,y-19,5,4,coral);c.oval(a+2,y-21,4,4,0x649ece);c.oval(a+12,y-15,4,4,0x469663);
}

void activityFront(Canvas c,const Scene &s,const Pose &p){
  int down=roundPx((1-activityBlend(s))*88);
  switch(s.activity){
    case AtWork:workTable(c,p,s.time,down);break;
    case Lifting:workout(c,s,p);break;
    case Reading:story(c,p,s.time,down);break;
    case Eating:noodles(c,p,s.time,down);break;
    case CoffeeBreak:cocoa(c,p,s.time,down);break;
    case OutWalking:sneakers(c,p,down);break;
    case Meditating:stillness(c,p,s.time,down);break;
    case Sleeping:quilt(c,p,down);break;
    case Cooking:kitchen(c,p,s.time,down);break;
    case Painting:easel(c,p,s.time,down);break;
  }
}
