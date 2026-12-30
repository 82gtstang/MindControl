#include "CrewPlan.h"
#include "FleetPlan.h"
#include "NavalPlan.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <iterator>
#include <limits>

namespace
{
using namespace CoopNet;
using namespace CrewPlan;
static_assert(ShipCount==FleetPlan::Merchant && std::size(NavalPlan::Stations)==2);
static_assert(scale(0)==2. && scale(1)==1.);
static_assert(mayFire(false,false) && !mayFire(true,false) && mayFire(true,true));

void clearance()
{
 for(int pier=0;pier<12;++pier)
 {
  // Both berths can be occupied. Even the longest cannon barrels must clear.
  assert(std::abs(side(pier,2.)-side(pier,1.))>3.*NavalPlan::Lip);
  for(double size:{1.,2.})
  {
   assert(berth(size)>950.*size);
   assert(std::hypot(berth(size),side(pier,size))<reach(size));
  }
 }
 for(int ship=0;ship<ShipCount;++ship)
 {
  const double size=scale(ship);
  assert(size==(ship==0?2.:1.));
  const double mast=FleetPlan::Carrack(ship)?-50.:0.;
  assert(FleetPlan::Deck*size==(ship==0?278.:139.));
  for(bool gunner:{false,true})
  {
   const double x=station(gunner),clear=48./size;
   const auto& beam=FleetPlan::Footing[1];
   assert(x-clear>beam.aft && x+clear<beam.fore);
   assert(x-clear>-523. && x+clear<542.);
   assert(std::abs(x-mast)>clear+33.);
   for(double gun:NavalPlan::Stations)
    assert(std::hypot(x-gun,191.)>clear+80.);
  }
  assert((station(true)-station(false))*size>96.);
  for(int other=-1;other<=ShipCount;++other)
   assert(accepts(ship,other,true,0.)==(other==ship));
  assert(!accepts(ship,ship,false,0.) && !accepts(ship,ship,true,.01));
  assert(!accepts(ship,ship,true,std::numeric_limits<double>::quiet_NaN()));
 }
 for(int bad:{-1,ShipCount,int(NoShip)}) assert(!accepts(bad,bad,true,0.));
}

Frame transfer(const Frame& sent,bool toHost)
{
 const auto bytes=encode(sent);
 Frame received;
 assert(!decode(bytes.data(),bytes.size(),!toHost,received));
 assert(decode(bytes.data(),bytes.size(),toHost,received));
 return received;
}

void voyage(int ship,int first)
{
 const double size=scale(ship);
 Frame host;
 host.sea.ship=Byte(ship);
 host.sea.fleet[ship]={42000.f,-28000.f,-250.f,90.f,1};
 host.player.flags=Aboard;
 host.player.hp=100;
 const auto& hull=host.sea.fleet[ship];
 // At yaw +90, forward is +Y and starboard is -X.
 host.player.x=hull.x;
 host.player.y=float(hull.y+station(false)*size);
 host.player.z=float(hull.z+FleetPlan::Deck*size+90.);
 Frame guest=transfer(host,false);
 assert(guest.sea.ship==ship && guest.sea.fleet[ship].claimed==1);
 assert(guest.player.flags&Aboard);
 Frame gunner;
 gunner.kind=Kind::Guest;
 gunner.player=guest.player;
 gunner.player.y=float(hull.y+station(true)*size);
 const auto partner=transfer(gunner,true);
 assert(partner.player.z==host.player.z && partner.player.y>host.player.y);

 for(int sign:{first,-first})
 {
  Frame click;
  click.kind=Kind::Use;
  click.target=guest.sea.ship;
  click.effect=Byte(sign<0?Action::FirePort:Action::FireStarboard);
  const auto request=transfer(click,true);
  const bool right=request.effect==Byte(Action::FireStarboard);
  assert(right==(sign>0));
  auto& delay=right?host.sea.right:host.sea.left;
  assert(accepts(host.sea.ship,int(request.target),partner.player.hp>0.f,delay));
  Frame volley;
  volley.kind=Kind::Volley;
  volley.target=host.sea.ship;
  volley.effect=Byte(right);
  // Both scaled muzzles must hit the same stationary target on this bank.
  constexpr double range=7800.;
  const double lift=(FleetPlan::Deck+NavalPlan::Height)*size;
  const double lip=NavalPlan::Lip*size;
  assert(NavalPlan::InArc(0.,range) && !NavalPlan::InArc(0.,-range));
  for(int i=0;i<2;++i)
  {
   const double shift=NavalPlan::Stations[i]*size;
   const auto aim=NavalPlan::Aim(-shift,range-lip,0.,0.,106.-lift);
   volley.shots[i]={float(hull.x-sign*lip),float(hull.y+shift),float(hull.z+lift),
                    float(-sign*aim.outward),float(aim.along),float(aim.up)};
  }
  delay=float(NavalPlan::Reload);
  assert(!accepts(ship,ship,true,delay));
  const auto echo=transfer(volley,false);
  assert(echo.target==guest.sea.ship && echo.effect==Byte(right));
  for(const auto& shot:echo.shots)
  {
   assert((hull.x-shot.x)*sign==342.*size && shot.z-hull.z==231.*size);
   const double seconds=(hull.x-sign*range-shot.x)/shot.vx;
   assert(seconds>0. && seconds<NavalPlan::SeaTime(shot.vz,lift));
   assert(std::abs(shot.y+seconds*shot.vy-hull.y)<.01);
   assert(std::abs(lift+NavalPlan::Rise(shot.vz,seconds)-106.)<.01);
  }
  guest=transfer(host,false);
  assert((right?guest.sea.right:guest.sea.left)==delay);
  if(sign==first)assert((right?guest.sea.left:guest.sea.right)==0.f);
 }
 assert(guest.sea.left>0.f && guest.sea.right>0.f);
 host.sea.ship=NoShip;
 host.sea.dock=0;
 host.player.flags=0;
 guest=transfer(host,false);
 assert(guest.sea.ship==NoShip && guest.sea.dock==0 && !(guest.player.flags&Aboard));
 assert(!accepts(host.sea.ship,ship,true,0.));
}
}

int main()
{
 clearance();
 for(int i=0;i<CoopNet::ShipCount;++i)
  for(int bank:{-1,1})voyage(i,bank);
 std::cout<<"Crew clearance, ship roles and both banks passed 16 round-trip voyages.\n";
}
