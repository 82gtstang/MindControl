#include "NavalPlan.h"
#include "FleetPlan.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <iterator>
#include <limits>

namespace
{
using namespace NavalPlan;
constexpr double muzzle=FleetPlan::Deck+Height;

bool close(double a,double b) {return std::abs(a-b)<1.e-7;}

void arc()
{
 assert(!InArc(0.,0.) && !InArc(0.,-1500.) && !InArc(0.,Lip));
 assert(InArc(0.,Lip+.01) && InArc(0.,Range) && !InArc(0.,Range+.01));
 for(double dir:{-1.,1.})
 {
  assert(InArc(dir*5000.,8000.) && !InArc(dir*5000.1,8000.));
  // An oblique target can be within the angular limit yet outside the
  // range circle. Check both sides of the 8-15-17 triangle.
  const double t=Range/17.;
  assert(InArc(dir*8.*t,15.*t-.1));
  assert(!InArc(dir*8.*t,15.*t+.1));
  assert(!InArc(dir*500.,-2500.));
 }
}

void freeShot(Solution shot)
{
 assert(shot.along==0. && shot.outward==Speed && shot.up==Lift);
 const double splash=SeaTime(shot.up,muzzle);
 const double apex=shot.up/Gravity;
 assert(0.<apex && apex<splash && splash>2.8 && splash<2.9);
 assert(close(Rise(shot.up,0.),0.));
 assert(Rise(shot.up,apex) > Rise(shot.up,apex-.001));
 assert(Rise(shot.up,apex) > Rise(shot.up,apex+.001));
 assert(close(muzzle+Rise(shot.up,splash),0.));
 assert(muzzle+Rise(shot.up,splash-.001)>0. && muzzle+Rise(shot.up,splash+.001)<0.);
 assert(shot.outward*splash>17000. && shot.outward*splash<17500.);
 assert(Reload<splash && splash<2.*Reload);
 assert(2.*Reload<Stun && Stun<3.*Reload);
}

void invalidTargets()
{
 using Limits=std::numeric_limits<double>;
 for(double invalid:{Limits::quiet_NaN(),Limits::infinity(),-Limits::infinity()})
 {
  assert(!InArc(invalid,7000.) && !InArc(100.,invalid));
  freeShot(Aim(invalid,2000.,0.,0.,0.));
  freeShot(Aim(0.,invalid,0.,0.,0.));
  freeShot(Aim(0.,2000.,invalid,0.,0.));
  freeShot(Aim(0.,2000.,0.,invalid,0.));
  freeShot(Aim(0.,2000.,0.,0.,invalid));
 }
 freeShot(Aim(0.,0.,0.,0.,0.));
 freeShot(Aim(50.,-2000.,0.,0.,-40.));
 freeShot(Aim(20.,2000.,Speed,0.,0.));
 freeShot(Aim(20.,2000.,0.,Speed+1.,0.));
 // Reject impossible timing rather than creating extreme vertical speeds.
 freeShot(Aim(0.,.059*Speed,0.,0.,50.));
 freeShot(Aim(0.,3.301*Speed,0.,0.,50.));
 freeShot(Aim(0.,10000.,0.,Speed-1.,50.));
}

// Check projectile and target positions independently in signed deck space.
// The two guns must meet the same ship from different origins.
void intercept(double side,double targetX,double targetY,double vx,double vy,double z)
{
 assert(InArc(targetX,side*targetY));
 assert(!InArc(targetX,-side*targetY));
 for(double station:Stations)
 {
  const double dx=targetX-station,dy=targetY-side*Lip;
  const auto shot=Aim(dx,side*dy,vx,side*vy,z-muzzle);
  assert(close(std::hypot(shot.along,shot.outward),Speed));
  assert(shot.outward>0.);
  const double t=dy/(side*shot.outward-vy);
  assert(t>=.06 && t<=3.3 && t<SeaTime(shot.up,muzzle));
  assert(close(station+shot.along*t,targetX+vx*t));
  assert(close(side*(Lip+shot.outward*t),targetY+vy*t));
  assert(close(muzzle+Rise(shot.up,t),z));
  if(vx==0. && vy==0.)assert(close(t,std::hypot(dx,dy)/Speed));
 }
}
}

int main()
{
 static_assert(std::size(Stations)==2 && Stations[0]<0. && Stations[1]>0.);
 arc();
 invalidTargets();
 for(double side:{-1.,1.})
  for(double z:{FleetPlan::Deck-40.,muzzle,FleetPlan::Stern(0)})
  {
   intercept(side,0.,side*1500.,0.,0.,z);
   intercept(side,0.,side*Range,0.,0.,z);
   intercept(side,4000.,side*10500.,-380.,side*600.,z);
   intercept(side,-3600.,side*8700.,240.,-side*480.,z);
   intercept(side,0.,side*6600.,640.,0.,z);
  }
 std::cout<<"Verified arc limits, 60 assisted contacts, reload, splash and fallback cases.\n";
}
