#include "MaggieEncounter.h"
#include <cassert>
#include <fstream>
#include <iostream>

using namespace Maggie;
static constexpr const char* clips[]={"Idle","Run","Attack","Perch","Drop","Ambush","DodgeL","DodgeR","Climb"};
static_assert(sizeof(clips)/sizeof(*clips)==Count);
static constexpr Vec road{35,-435};

static void cycle(int fps,std::ostream* trace)
{
 Encounter red;
 int sounds=0,hits=0,evades=0,returns=0;
 double cooldown=-1.;
 for(int i=0;i<fps*17;++i)
 {
  const double t=i/double(fps);
  const Vec hero=t<1.?Vec{790,-435}:road;
  const Mode prev=red.mode;
  const Vec old=red.at;
  const auto event=red.update({hero,{}},1./fps);
  assert(red.z>=0. && red.z<350.);
  assert(red.phase()>=0. && red.phase()<=1.);
  assert((old-red.at).length()<=800./fps);
  assert(red.at.y<=Base.y && std::abs(red.at.x)<650.);
  if(event.rustle)
  {
   assert(red.hidden() && !event.hit);
   if(sounds>0)assert(cooldown>0 && t-cooldown>=Cooldown-.001);
   ++sounds;
  }
  if(event.hit)
  {
   assert(red.mode==Mode::Strike && red.z==0 && (red.at-hero).length()<=176.);
   ++hits;
  }
  if(red.mode==Mode::Evade && prev!=red.mode)++evades;
  if(red.mode==Mode::Wait && prev==Mode::Ascend)
  {
   assert((red.at-Perch).length()<.001 && red.z==PerchHeight);
   ++returns;cooldown=t;
  }
  if(trace && sounds<=1 && (cooldown<0. || t-cooldown<1.4))
   *trace<<t<<','<<red.at.x<<','<<red.at.y<<','<<red.z<<','<<red.yaw<<','
         <<clips[red.clip]<<','<<red.phase()<<','<<event.rustle<<','<<event.hit<<','
         <<hero.x<<','<<hero.y<<'\n';
 }
 assert(sounds==2 && hits>=4 && evades>=4 && returns>=1);
 std::cout<<fps<<" fps, "<<sounds<<" drops, "<<hits<<" contacts, "<<evades<<" sidesteps, "<<returns<<" returns\n";
}
int main(int argc,char** argv)
{
 std::ofstream csv;
 if(argc>1)
 {
  csv.open(argv[1]);assert(csv);
  csv<<"time_s,x,y,z,yaw_deg,clip,phase,rustle,hit,hero_x,hero_y\n";
 }
 for(int fps:{15,24,30,60,120})cycle(fps,argc>1 && fps==24?&csv:nullptr);
 // Crossing at walking and maximum running speeds, in both directions.
 // Stopping dead just after takeoff should beat the prediction.
 for(double speed:{-520.,-180.,180.,520.})
 {
  Encounter crossing;
  double x=speed<0.?900.:-900.;
  int hits=0;
  for(int frame=0;frame<600;++frame)
  {
   auto event=crossing.update({{x,-435},{speed,0.}},1./30.);
   if(event.hit)++hits;
   x+=speed/30.;
  }
  assert(hits>0 && crossing.mode==Mode::Wait);
 }
 Encounter feint;
 double rx=900.;
 while(feint.mode!=Mode::Falling && rx>-500.)
 {
  feint.update({{rx,-435},{-520,0}},1./30.);
  rx-=520./30.;
 }
 assert(feint.mode==Mode::Falling);
 const auto landing=feint.end;
 for(int i=0;i<36;++i)assert(!feint.update({{rx,-435},{}},1./30.).hit);
 assert((feint.end-landing).length()<.001);
 // Inside the town, behind cover, and under Veil.
 Encounter red;
 for(int i=0;i<100;++i)
 {
  assert(!red.update({{1200,-435},{}},.05).rustle);
  assert(!red.update({road,{},false},.05).rustle);
  assert(red.mode==Mode::Wait);
 }
 // A break of line of sight during the warning cancels the jump.
 assert(red.update({road,{}},.04).rustle);
 red.update({road,{},false},.04);
 assert(red.mode==Mode::Wait);
 // Escape after takeoff. Landing is committed, strikes cannot home in or hit through cover.
 for(int i=0;i<100;++i)
 {
  if(red.mode==Mode::Falling) break;
  red.update({road,{}},.05);
 }
 assert(red.mode==Mode::Falling);
 for(int i=0;i<100;++i)assert(!red.update({road,{},false},.05).hit);
 assert(red.mode==Mode::Wait);
 // Root disables evasion. Cooldown prevents dodge spam. A committed attack can be punished.
 red.at={200,-435};red.z=0.;red.enter(Mode::Chase,Run);
 assert(!red.evadeHit({road,{},true,true},.1));
 assert(!red.evadeHit({road,{}},.7));
 assert(red.evadeHit({road,{}},.3));
 red.update({road,{}},.1);
 assert(red.evadeHit({road,{}},.9));
 const Vec pinned=red.at;
 red.update({road,{},true,true},.08);
 assert(red.mode==Mode::Chase && (red.at-pinned).length()<.001);
 red.update({road,{}},.01);
 assert((red.at-pinned).length()<=4.19);
 assert(!red.evadeHit({road,{}},.1));
 red.enter(Mode::Strike,Attack);red.dodgeLock=0.;
 assert(!red.evadeHit({road,{}},.1));
 for(int i=0;i<20;++i)assert(!red.update({road,{},true,false,true},.05).hit);
}
