#include "MarketLife.h"
#include <cassert>
#include <iostream>

int main()
{
 using namespace RavenFair;
 using RavenPlan::Dist2;
 using RavenPlan::Sq;
 using RavenPlan::Market;
 constexpr int n=Pedestrians+Bystanders;
 Motion last[n]{};
 bool watch[2]={},ranger[2]={};
 for(int i=0;i<n;++i)
 {
  const auto actor=Crowd[i];
  const int group=i<Pedestrians?0:1;
  if(actor.look==Costume::Watch)
  {
   watch[group]=true;
   assert(OnWatch(actor.look) && actor.role==MarketGestures::Sentry);
  }
  if(actor.look==Costume::Ranger)
  {
   ranger[group]=true;
   assert(OnWatch(actor.look) && actor.role==MarketGestures::Scout);
  }
 }
 assert(watch[0] && watch[1] && ranger[0] && ranger[1]);
 for(int i=0;i<Stalls+n;++i)
 {
  const double tempo=ActionTime(1.,i)-ActionTime(0.,i);
  assert(tempo>.93 && tempo<1.07);
  if(i) assert(std::abs(tempo-ActionTime(1.,i-1)+ActionTime(0.,i-1))>1.e-5);
 }
 double minGap=1e9, minStall=1e9, peakTurn=0.,peakSpeed=0.;
 for(int i=0;i<Stalls;++i)
 {
  const Point f=Front(i), c=RavenPlan::Stall(i);
  const Point customer{c.x+206.*f.x,c.y+206.*f.y};
  assert(Dist2(Behind(i),customer)<Sq(290.));
  assert(Dist2(customer,Market)<Sq(1900.));
  for(int j=0;j<Stalls;++j) if(j!=i) assert(Dist2(customer,Behind(j))>Sq(290.));
 }
 for(double route:{20.,440.,7200.,29000.})
 {
  auto old=Commute(0.,route,170.);
  for(int f=1;f<=60*620;++f)
  {
   auto walk=Commute(f/60.,route,170.);
   assert(walk.distance>=-1e-5 && walk.distance<=route+1e-5);
   assert(std::abs(walk.distance-old.distance)<2.21);
   assert(std::abs(walk.turn-old.turn)<3.3);
   assert(std::abs(walk.speed-old.speed)<6.);
   old=walk;
  }
 }
 // Meet a stationary customer at the midpoint of each lane, from both sides.
 for(int k=0;k<Pedestrians;++k)
 {
  for(double cross:{-60.,0.,60.})
  {
   const Point player{Market.x+(k<4?784.:1030.)+cross,0.};
   Passing lane;
   double closest=1.e8;
   Motion prev{};
   for(int f=0;f<60*90;++f)
   {
    const double t=f/60.;
    auto step=Patron(k,t);
    lane.Apply(step,player,t,Crowd[k].width*Crowd[k].height);
    closest=std::min(closest,std::sqrt(Dist2(player,step.at)));
    if(f>0)
    {
     assert(Dist2(step.at,prev.at)<Sq(3.2));
     assert(std::abs(std::remainder(step.yaw-prev.yaw,360.))<5.);
    }
    prev=step;
   }
   assert(closest>77.);
  }
 }
 // Two minutes of clock time, including a full lap in each direction.
 for(int frame=0;frame<=7200;++frame)
 {
  Motion now[n]{};
  for(int i=0;i<n;++i)
  {
   const Motion p=Patron(i,frame/60.);
   now[i]=p;
   assert(Dist2(p.at,Market)>Sq(410.));
   assert(p.phase>=0. && p.phase<1.);
   assert(std::abs(p.look)<.51);
   if(i>=Pedestrians) assert(p.speed==0.);
   const double blend=WalkBlend(p.speed,Crowd[i].height);
   if(p.speed==0.) assert(blend==0.);
   if(p.speed>120.) assert(blend==1.);
   for(int j=0;j<i;++j) minGap=std::min(minGap,std::sqrt(Dist2(p.at,now[j].at)));
   for(int j=0;j<Stalls;++j) minStall=std::min(minStall,std::sqrt(Dist2(p.at,RavenPlan::Stall(j))));
   if(!frame) continue;
   const double speed=60.*std::sqrt(Dist2(p.at,last[i].at));
   const double turn=std::abs(std::remainder(p.yaw-last[i].yaw,360.));
   peakTurn=std::max(peakTurn,turn);
   peakSpeed=std::max(peakSpeed,speed);
   assert(std::abs(speed-p.speed)<4.);
   assert(std::abs(p.look-last[i].look)<.036);
   assert(std::abs(blend-WalkBlend(last[i].speed,Crowd[i].height))<.15);
   if(i<Pedestrians)
   {
    const double stride=147.*Crowd[i].height*Crowd[i].width/170.;
    const double walked=std::remainder(p.phase-last[i].phase,1.)*stride;
    assert(std::abs(walked-speed/60.)<.001);
   }
  }
  std::copy(now,now+n,last);
 }
 std::cout<<"Fair: closest pair "<<minGap<<" cm, nearest booth "<<minStall<<" cm, fastest "<<peakSpeed<<" cm/s, max turn "<<peakTurn<<" degrees/frame\n";
 assert(minGap>82. && minStall>315. && peakSpeed<145. && peakTurn<2.);
}
