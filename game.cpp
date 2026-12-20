#include <ctime>
#include <cctype>
#include <utility>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>
#include <termios.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <poll.h>
#include <csignal>
using namespace std;
struct Box{double x,y,z,w,h,d,l;int id=0;};
vector<Box> scene;
struct Actor{double x,z;int hp;};
vector<Actor> bots,loot;
double x,z,a,p,eye=1.5,remaining,attack;
int level,cash=40,rep,med=1,bag,parts,armor,hp,ammo,mapid;
bool raid,light=true;
string msg;
volatile sig_atomic_t done=0;
void save(){
 ofstream f(".profile.tmp");
 f<<cash<<" "<<rep<<" "<<med<<" "<<level<<" "<<armor;
 f.close();if(!f||rename(".profile.tmp",".profile"))msg="SAVE ERROR";
}
bool training=false,walking=false,paused=false;char flash=0,pending=0;double speed=.12,stepTime=0;
void enter(int m){
 training=false;walking=false;
 mapid=m;raid=m!=0;x=0;z=2;a=p=0;eye=1.5;
 hp=100;ammo=24;remaining=180;attack=0;bag=parts=0;
 scene.clear();bots.clear();loot.clear();
 scene={{0,-.2,12,12,.2,13,.52},{-12,3,12,.2,3,13,.7},{12,3,12,.2,3,13,.7},
 {0,3,-1,12,3,.2,.6},{0,3,25,12,3,.2,.6},{0,2,24.7,2,2,.1,1.8}};
 for(int i=-1;i<=1;i+=2){
  for(int j=0;j<4;j++){
   double u=i*(4+(j+m)%3),v=6+j*5;
   scene.push_back({u,1.3,v,1.6,1.3,1,.48+.1*j});
   scene.push_back({i*9.,3,v,.35,3,.35,.85});
   scene.push_back({i*6.,5.8,v,6,.2,.26,.6});
   if(raid)loot.push_back({u,v-1.8,1+rand()%5});
  }
 }
 if(raid){
  loot.push_back({0,5,3});
  for(int j=0;j<m+1;j++)bots.push_back({double(j%2?2:-2),11.+j*3,2});
  msg="Collect bright cases (E). Exit at far bright gate.";
 }else{
  scene.push_back({-2,1,6,.45,1,.4,.95});
  for(int j=0;j<level;j++)scene.push_back({8.,.5+j,3,1,.48,1,.8});
 }
}
bool freeAt(double u,double v){
 for(auto b:scene)if(b.y+b.h>0&&b.y-b.h<1.8&&abs(u-b.x)<b.w+.32&&abs(v-b.z)<b.d+.32)return false;
 return true;
}
bool clearPath(double u,double v){
 int n=int(hypot(u-x,v-z)*5)+1;
 for(int i=1;i<n;i++)if(!freeAt(x+(u-x)*i/n,z+(v-z)*i/n))return false;
 return true;
}
// Full 3D slab intersections. Rays use camera-space depth, not radial distance.
double hit(Box b,double dx,double dy,double dz,double &shade){
 double lo=0,hi=100;
 auto slab=[&](double t,double r,double w,double s){
  if(abs(r)<1e-9)return abs(t)<=w;
  double q=(t-w)/r,k=(t+w)/r;if(q>k)swap(q,k);
  if(q>lo){lo=q;shade=s;}hi=min(hi,k);return hi>=lo;
 };
 return slab(b.x-x,dx,b.w,.63)&&slab(b.y-eye,dy,b.h,1)&&slab(b.z-z,dz,b.d,.83)?lo:101;
}
int target=-1;
string frame(int W,int H){
 auto boxes=scene;
 for(auto l:loot)if(l.hp){
  boxes.push_back({l.x,.35,l.z,.55,.35,.4,1.25});
  boxes.push_back({l.x,.75,l.z,.58,.06,.43,2});
 }
 for(int i=0;i<int(bots.size());i++){
  auto b=bots[i];if(!b.hp)continue;
  boxes.push_back({b.x,1,b.z,.42,.55,.3,.28,i+1});
  boxes.push_back({b.x,1.77,b.z,.23,.22,.23,1.35,i+1});
  for(double s:{-.2,.2})boxes.push_back({b.x+s,.25,b.z,.13,.25,.16,.35,i+1});
 }
 string out,ramp=" .`:,;il!+~_-?][}{1)(|/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
 double c=cos(a),s=sin(a),cp=cos(p),sp=sin(p);
 target=-1;
 for(int j=0;j<H;j++){
 string row(W,' ');
 for(int i=0;i<W;i++){
  double u=(i-W/2)*1.274/W,v=(H/2-j)*2.548/W;
  double f=cp-v*sp,dx=s*f+c*u,dy=sp+v*cp,dz=c*f-s*u;
  double depth=100,L=.42;int id=0;
  for(auto b:boxes){
   double sh=1,t=hit(b,dx,dy,dz,sh);
   if(t>=depth)continue;
   depth=t;id=b.id;
   double texture=((int(floor(x+dx*t))+int(floor(z+dz*t))+int(floor(eye+dy*t)))&1)?.91:1.;
   L=b.l*sh*texture*(1.07+(light?.65/(1+5*(u*u+v*v)):0))/(1+.021*t);
  }
  row[i]=ramp[clamp(int(L*(ramp.size()-1)),0,int(ramp.size()-1))];
  if(i==W/2&&j==H/2){target=id-1;row[i]=id?'X':'+';}
 }
 out+="\033["+to_string(j+4)+";1H"+row;
 }
 return out;
}
void finish(bool ok){
 if(ok){cash+=bag;rep+=(parts>0&&mapid==rep+1);msg="Extracted +"+to_string(bag)+" credits";}
 else msg="Raid lost. Cargo gone.";
 enter(0);save();
}
void handle(char k);
void key(char k){
 flash=k;
 if(k=='p'||(k=='q'&&!paused)){paused=!paused;pending=0;walking=false;msg=paused?"Paused | HOME or QUIT then CONFIRM":"Ready";return;}
 if(paused){
 if(k=='q'||k=='r'){pending=k;msg=k=='q'?"Confirm quit":"Confirm return home (lose cargo)";}
 else if(k=='y'&&pending){if(pending=='q')done=1;else enter(0);paused=false;pending=0;msg="Home";}
 else if(k=='+'||k=='-'){speed=clamp(speed+(k=='+'?.03:-.03),.03,.3);msg="Turn "+to_string(int(speed*57))+" degrees";}
 else if(k=='0')p=0;
 return;
 }
 if(k=='r'){paused=true;pending='r';msg="Confirm return home";return;}
 if(k=='9'&&!raid){enter(1);training=true;bots.clear();remaining=0;msg="TRAIN: walk forward, tap LOOT, find bright gate";return;}
 if(k=='e'&&!raid){msg="TRAIN = safe practice | DEPOT = first mission | MENU = pause";return;}
 if(k=='t'){walking=!walking;return;}
 if(k=='s'||k=='w')walking=false;
 if(k=='j'||k=='l'){a+=k=='j'?-speed:speed;return;}
 if(training&&k=='e'&&z>22&&abs(x)<2){enter(0);msg="Practice complete";return;}
 if(training&&k==' ')ammo=25;
 handle(k);
}
void handle(char k){
 if(k=='q'){done=1;return;}
 if(k=='j')a-=.08;if(k=='l')a+=.08;
 if(k=='i'||k=='k')p=clamp(p+(k=='i'?.07:-.07),-1.5,1.5);
 if(k=='0')p=0;
 if(k=='c')eye=eye>1?.85:1.5;
 if(k=='f')light=!light;
 double move=(k=='w')-(k=='s'),side=(k=='d')-(k=='a');
 double u=x+.55*(move*sin(a)+side*cos(a)),v=z+.55*(move*cos(a)-side*sin(a));
 if(freeAt(u,z))x=u;if(freeAt(x,v))z=v;
 if(!raid){
  if(k>='1'&&k<='3'){
   if(k-'1'<=rep)enter(k-'0');else msg="Need more reputation";
  }
  if(k=='b'&&cash>=20){cash-=20;med++;msg="Medkit bought";save();}
  if(k=='u'&&cash>=60&&level<4){cash-=60;level++;msg="Storage upgraded";save();}
  if(k=='v'&&rep>=1&&cash>=80&&!armor){armor=1;cash-=80;msg="Armor equipped";save();}
  return;
 }
 if(k=='h'&&med&&hp<100){med--;hp=min(100,hp+45);save();}
 if(k==' '&&ammo){
  ammo--;msg="Miss";
  if(target>=0&&target<int(bots.size())&&bots[target].hp){
   auto &b=bots[target];msg="Hit";if(!--b.hp){loot.push_back({b.x,b.z,4});msg="Down";}
  }
  target=-1;
 }
 if(k=='e'){
  if(z>22&&abs(x)<2){finish(true);return;}
  msg="Nothing nearby";
  for(auto &b:loot)if(b.hp&&hypot(x-b.x,z-b.z)<1.9&&clearPath(b.x,b.z)){
   if(parts>=4+level){msg="Bag full";break;}
   bag+=b.hp*7*mapid;parts++;b.hp=0;msg="Cargo secured";break;
  }
 }
 if(k=='r')finish(false);
}
void tick(double dt){
 if(!raid)return;
 remaining-=dt;attack-=dt;
 for(auto &b:bots)if(b.hp){
  double d=hypot(x-b.x,z-b.z);
  if(d>7||!clearPath(b.x,b.z))continue;
  if(d>1.3){double t=dt*(.7+.2*mapid)/d;b.x+=(x-b.x)*t;b.z+=(z-b.z)*t;}
  else if(attack<=0){hp-=armor?4:7;attack=2.6;msg="Under attack";}
 }
 if(hp<=0||remaining<=0)finish(false);
}
int main(int argc,char**){
 srand(time(nullptr));enter(0);
 if(argc>1){
 key('9');if(!training||!bots.empty())return 3;
 key('p');key('r');key('y');if(raid||paused)return 4;
  enter(1);for(int i=0;i<5;i++)key('w');key('e');
  if(parts!=1||frame(177,165).empty())return 1;
  for(int i=0;i<34;i++)key('w');
  if(z<=22||!freeAt(x,z))return 2;
  puts("Route and render OK");return 0;
 }
 ifstream(".profile")>>cash>>rep>>med>>level>>armor;
 termios old{};if(tcgetattr(0,&old))return 1;auto t=old;cfmakeraw(&t);
 signal(SIGTERM,[](int){done=1;});signal(SIGINT,[](int){done=1;});
 tcsetattr(0,TCSANOW,&t);printf("\033[?1049h\033[?1000h\033[?1006h\033[?25l\033[?7l\033[0;37;40m");
 using Clock=chrono::steady_clock;auto last=Clock::now();
 string prev;int pw=0,ph=0;
 while(!done){
  winsize ws{};ioctl(1,TIOCGWINSZ,&ws);
  int panel=clamp(int(ws.ws_row)/3,8,60);
  int W=clamp(int(ws.ws_col),10,300),H=clamp(int(ws.ws_row)-4-panel,4,240);
  auto now=Clock::now();double dt=chrono::duration<double>(now-last).count();last=now;
  if(!paused){
 if(!training)tick(min(dt,.5));
 if(walking&&(stepTime-=dt)<=0){double ox=x,oz=z;handle('w');stepTime=.15;if(x==ox&&z==oz)walking=false;}
 }
  string hud=raid?"Zone "+to_string(mapid)+" HP "+to_string(hp)+" Ammo "+to_string(ammo)+" Time "+to_string(int(remaining))+" Bag "+to_string(parts)+"/"+to_string(4+level)+" $"+to_string(bag)+" Exit dx "+to_string(int(-x))+" dz "+to_string(int(24-z)):
  "TARKISH | HOME $"+to_string(cash)+" REP "+to_string(rep)+" MED "+to_string(med)+" STORE "+to_string(level)+(rep>=3?" | CAMPAIGN WON":" | Goal: clear zones 1-2-3");
  if(training)hud="TRAINING | Safe | MENU > HOME? > CONFIRM to leave";
  if(raid){double rel=atan2(-x,24-z)-a;hud+=" | Gate "+to_string(int(atan2(sin(rel),cos(rel))*57.296))+" deg (+right) Tilt "+to_string(int(p*57));}
  string img=frame(W,H);
  if(W!=pw||H!=ph){printf("\033[2J");prev.clear();pw=W;ph=H;}
  printf("\033[H\033[2K%s\033[2;1H\033[2K%s\033[3;1H\033[2K%s",hud.c_str(),raid?"E loot/exit  SPACE fire  H heal  R abandon":"1 Depot  2 Yard  3 Plant | B med $20  U bag $60  V armor $80",msg.c_str());
  if(img!=prev){fputs(img.c_str(),stdout);prev=move(img);}

  string keys=paused?"p+-qyrp0":raid?"wti0adjlsk e hcfp":"wti0adjlske9123pbuvf";
  if(raid&&!paused)keys="wti0adjlsk ehcfp";
  int rows=keys.size()/4,top=H+4;
  auto label=[&](char b)->string{
   switch(b){
   case 'w':return "FORWARD";case 't':return walking?"STOP":"AUTO WALK";
   case 'i':return "LOOK UP";case '0':return "CENTER";
   case 'a':return "LEFT";case 'd':return "RIGHT";case 'j':return "TURN <";case 'l':return "TURN >";
   case 's':return "BACK";case 'k':return "LOOK DOWN";case ' ':return "FIRE";
   case 'e':return !raid?"HELP":z>22&&abs(x)<2?"EXIT":"LOOT";
   case '9':return "TRAIN";case 'p':return "MENU";case 'h':return "HEAL";
   case 'c':return "CROUCH";case 'f':return "LIGHT";case '1':return "DEPOT";case '2':return "YARD";
   case '3':return "PLANT";case 'b':return "MED $20";case 'u':return "BAG $60";case 'v':return "ARMOR $80";
   case '+':return "FASTER";case '-':return "SLOWER";case 'q':return "QUIT?";
   case 'y':return "CONFIRM";case 'r':return "HOME?";default:return "RESUME";}
  };
  if(paused)keys="p+-qryp0";
  for(int n=0;n<rows*4;n++){
   int left=n%4*W/4,right=(n%4+1)*W/4,width=right-left;
   string name=keys[n]=='p'&&paused?"RESUME":label(keys[n]);
   name.resize(min(int(name.size()),width));
   int start=top+(n/4)*panel/rows,end=top+(n/4+1)*panel/rows;
   for(int line=start;line<end;line++){
    string bar(width,line==start?'-':' ');bar[0]='|';
    if(line==(start+end)/2)bar.replace((width-name.size())/2,name.size(),name);
    printf("\033[%d;%dH%s%s\033[0m",line,left+1,((keys[n]=='t'&&walking)||keys[n]==flash)?"\033[7m":"",bar.c_str());
   }
  }
  flash=0;
  fflush(stdout);
  pollfd fd{0,POLLIN,0};if(poll(&fd,1,35)>0){char k;if(read(0,&k,1)!=1)break;if(k==3)break;
  if(k==27){
   string seq;
   while(seq.size()<35&&poll(&fd,1,25)>0){
    if(read(0,&k,1)!=1)break;
    seq+=k;if(k=='M'||k=='m')break;
   }
   int b,mx,my;
   if(k!='M'||sscanf(seq.c_str(),"[<%d;%d;%dM",&b,&mx,&my)!=3||b||mx<1||mx>W||my<1)continue;
   if(my<top){if(paused)continue;k=mx<W/3?'j':mx>2*W/3?'l':'e';}
   else if(my<top+panel)k=keys[((my-top+1)*rows-1)/panel*4+(mx*4-1)/W];
   else continue;
  }key(char(tolower((unsigned char)k)));}
 }
 tcsetattr(0,TCSANOW,&old);printf("\033[0m\033[?7h\033[?25h\033[?1006l\033[?1000l\033[?1049l");
}
