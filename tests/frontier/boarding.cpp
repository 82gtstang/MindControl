#include "SternBoarding.h"
#include "FleetPlan.h"
#include <cassert>
#include <limits>
#include <iostream>

int main()
{
 using namespace SternBoarding;
 static_assert(chance(-1)==50 && chance(0)==50 && chance(10)==60 && chance(25)==75 &&
               chance(49)==99 && chance(50)==100 && chance(1000)==100);
 CryptSkills::Training trained;
 constexpr int balance=static_cast<int>(CryptSkills::Id::Balance);
 assert(chance(trained)==50);
 assert(chance(CryptSkills::Effective(trained,true))==100 && chance(trained)==50);
 for(int rank=0;rank<=CryptSkills::MaxRank;++rank)
 {
  if(rank)assert(trained.Change(99,balance,1));
  assert(chance(trained)==50+rank);
  for(int hz:{15,30,60,120})
  {
   int wins=0;
   for(int roll=1;roll<=100;++roll)
   {
    Passage attempt;
    attempt.start(2,true,chance(trained),roll);
    while(!attempt.arrived())attempt.advance(1./hz,3.6);
    assert(attempt.slipping()==(roll>50+rank));
    if(attempt.slipping())assert(attempt.progress==0. && attempt.quiet);
    attempt.land();
    if(attempt.active())
    {
     ++wins;
     assert(attempt.progress==1. && attempt.quiet);
     attempt.start(2,false,chance(0),100);
     assert(!attempt.slipping());
     attempt.advance(20.,3.6);
     assert(attempt.arrived() && attempt.progress==0.);
     attempt.land();
    }
    assert(!attempt.active() && !attempt.quiet);
   }
   assert(wins==50+rank);
  }
 }
 assert(trained.Change(99,balance,-1) && chance(trained)==99);
 Passage hitch;
 hitch.start(0,true,chance(0),51);
 hitch.advance(45.,7.);
 assert(hitch.slipping() && !hitch.arrived() && hitch.progress==.24);
 hitch.clear();
 hitch.start(0,true,chance(0),50);
 hitch.advance(45.,7.);
 assert(hitch.arrived() && hitch.progress==1. && !hitch.slipping());
 std::cout<<"All 51 Balance ranks and 100 rolls passed at four frame rates.\n";
 assert(atFoot(0.,0.,38.) && atFoot(-140.,80.,-95.) && atFoot(0.,200.,0.));
 assert(!atFoot(125.,0.,0.) && !atFoot(-211.,0.,0.) && !atFoot(0.,0.,-151.));
 assert(atHead(30.,0.,2.) && !atHead(0.,0.,-201.) && !atHead(0.,146.,0.));
 for(int slot=0;slot<=FleetPlan::Merchant;++slot)for(int hz:{15,30,60,120})
 {
  Passage p;
  assert(!p.active());
  p.start(slot,true,chance(0),50);
  assert(p.active() && p.quiet && p.climbing() && p.slot==slot);
  p.advance(-1.,4.);
  p.advance(std::numeric_limits<double>::infinity(),4.);
  p.advance(.1,0.);
  assert(p.grip()==0. && p.progress==0.);
  const double scale=CrewPlan::scale(slot);
  const double duration=FleetPlan::LadderTime(slot,scale);
  double time=0.;
  for(;time<10. && !p.arrived();time+=1./hz)
  {
   const double old=p.progress;
   p.advance(1./hz,duration);
   assert(p.progress>=old && p.progress<=1. && p.grip()>=0. && p.grip()<=1.);
   if(p.approach<1.)assert(p.progress==0.);
   const auto pt=FleetPlan::LadderPath(slot,p.progress,scale,96.,42.);
   const double angle=time*.052;
   const double sx=5200.*std::cos(angle),sy=13000.*std::sin(angle);
   const double yaw=std::atan2(13000.*std::cos(angle),-5200.*std::sin(angle));
   const double c=std::cos(yaw),s=std::sin(yaw);
   const double x=sx+scale*(c*pt.x-s*pt.y),y=sy+scale*(s*pt.x+c*pt.y);
   const double lateral=-(x-sx)*s+(y-sy)*c;
   assert(std::abs(lateral-FleetPlan::LadderY*scale)<1.e-6);
   if(p.progress<FleetPlan::LadderRiseEnd)
     assert(std::abs((x-sx)*c+(y-sy)*s-FleetPlan::LadderX*scale+47.)<1.e-6);
  }
  assert(std::abs(time-duration-.29)<1.01/hz && p.arrived());
  p.land();
  assert(!p.climbing() && p.active() && p.quiet);
  p.quiet=false;
  p.start(slot,false,chance(0),100);
  assert(!p.quiet && !p.arrived());
  p.advance(1.,duration);
  assert(p.progress<1. && p.progress>0.);
  p.advance(40.,duration);
  assert(p.arrived() && p.progress==0.);
  p.land();
  assert(!p.active() && !p.climbing() && !p.quiet);
  p.start(slot,true,chance(0),50);
  p.advance(1.,duration);
  p.clear();
  assert(!p.active() && !p.quiet && p.progress==0.);
 }
 std::cout<<"Stern approach, ascent, stealth exit, descent and cancellation passed.\n";
}
