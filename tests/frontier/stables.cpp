#include "StableSites.h"
#include "FrontierTownPlan.h"
#include <cassert>
#include <limits>
#include <iostream>

namespace
{
using namespace TownStables;
using Frontier::Point;
constexpr double R=42.,H=192.;

void access(int index)
{
 const auto site=Location(index);
 const auto yard=YardLift(index);
 const auto near=[&](double x,double y,double height=96.)
 {
  const auto p=site.at(x,y);
  return ShopAt(p.x,p.y,site.floor+height);
 };
 assert(Marker(index).x==site.center.x && Marker(index).y==site.center.y);
 const double a=Yaw(index)*.017453292519943295;
 assert(std::abs(site.front.x-std::cos(a))<1.e-8 && std::abs(site.front.y-std::sin(a))<1.e-8);
 assert(near(0,0)==index && near(225,0)==index && near(315,250)==index);
 assert(near(0,StallY)==-1 && near(-260,0)==-1 && near(0,390)==-1);
 assert(near(0,0,-180.)==-1 && near(0,0,350.)==-1 && near(DeliveryX,0)==-1);
 assert(near(DeliveryX-270.,0)==-1 && near(365.,0)==index);
 assert(yard>0. && yard<45. && yard+18.<=45.);
 int floors=0,slopes=0,walls=0;
 Build(index,[&](const Part& b)
 {
  assert(b.dx>0. && b.dy>0. && b.dz>0. && b.finish<Finishes);
  if(!Solid(b.finish))return;
  // Lower edge of the actual tilted roof. It must clear both the rider
  // and the stall displays. Every other collision box is axis aligned.
  if(b.roll!=0.)
  {
   const double t=b.roll*.017453292519943295;
   assert((b.finish==Tile || b.finish==Beam) && b.z-.5*(std::abs(std::sin(t))*b.dy+std::abs(std::cos(t))*b.dz)>260.);
   if(b.finish==Tile)++slopes;
   return;
  }
  const double low=b.z-b.dz*.5,high=b.z+b.dz*.5;
  if(low>260.)return;
  if(low<0. && high<=yard)
  {
   ++floors;
   if(high==yard)assert(std::abs(b.x-DeliveryX)+140.<b.dx*.5 && b.dy>180.);
   return;
  }
  ++walls;
  // Both display pens and the purchase pad accept a 280 x 110 cm horse.
  for(double y:{-StallY,0.,StallY})
  {
   const double x=y==0.?DeliveryX:StallX;
   assert(std::abs(x-b.x)>140.+b.dx*.5 || std::abs(y-b.y)>55.+b.dy*.5);
  }
  // Sweep both edges and the centre of a 1.84 m path through the doorway.
  if(low>H+yard)return;
  for(int x=-150;x<=900;x+=5)for(double y:{-50.,0.,50.})
  {
   const double dx=std::max(0.,std::abs(x-b.x)-b.dx*.5);
   const double dy=std::max(0.,std::abs(y-b.y)-b.dy*.5);
   assert(std::hypot(dx,dy)>R);
  }
 });
 assert(floors==2 && slopes==2 && walls>=10);
}

void regional(int index)
{
 const auto site=Location(index);
 const auto town=Frontier::Towns[index].center;
 const auto& district=Frontier::Borough::Plan(index);
 // Sample the entire building, both eaves, pickup pad and the approach
 // to the centre of the east avenue against the actual town generator.
 for(int x=-280;x<=1100;x+=20)for(int y=-400;y<=400;y+=20)
 {
  const auto p=site.at(x,y);
  assert(Frontier::Span(p,town)<Frontier::TownRadius);
  assert(Frontier::Elevation(p)==Frontier::TownZ);
  const Point local{p.x-town.x,p.y-town.y};
  if(x<=800)assert(local.x>260.);
  for(const auto& lot:district.lots)
  {
   const auto& kit=Frontier::Borough::Models[lot.kind];
   assert(Frontier::Span(local,lot.base)>std::hypot(kit.halfWidth,kit.halfDepth)+R);
  }
  for(const auto& plant:district.garden)
   assert(Frontier::Span(local,plant.at)>(plant.tree?Ford::Radius[plant.kind]*plant.scale:120.)+R);
  for(const auto& sign:district.signs)
   assert(Frontier::Span(local,sign.foot)>210.+R);
 }
}

void local()
{
 const auto base=Location(Original);
 for(int x=-280;x<=800;x+=10)for(int y=-400;y<=400;y+=10)
 {
  const auto p=base.at(x,y);
  // The original square, its cottages, benches, quest givers and merchant.
  assert(std::abs(p.x-2420.)<=1750. && std::abs(p.y-4800.)<1680.);
  assert(p.y>3720.+230.+R && p.y<5800.-75.-R);
  if(x<=280)assert(p.x<1300.);
  if(x>280 && std::abs(y)>150)continue;
  for(int i=0;i<5;++i)assert(Frontier::Span(p,{1450.+i*400.,4985.})>140.);
  assert(Frontier::Span(p,{2400.,5235.})>140.);
 }
 const auto reserve=RavenReservation();
 const auto site=Location(Raven);
 for(int x=-280;x<=800;x+=10)for(int y=-400;y<=400;y+=10)
 {
  const auto p=site.at(x,y);
  const RavenPlan::Point q{p.x,p.y};
  assert(RavenPlan::Contains(reserve,q,0.) && !RavenPlan::InChannel(q,1150.));
  assert(!RavenPlan::BesideWall(q,150.) && RavenPlan::Harbor2(q)>1.42);
  assert(std::abs(q.y)>250.);
  for(auto house:RavenPlan::Homes)assert(RavenPlan::Dist2(q,house.pos)>RavenPlan::Sq(1050.));
  for(auto feature:{RavenPlan::Market,RavenPlan::Inn,RavenPlan::Pub,RavenPlan::Temple,RavenPlan::Guild,RavenPlan::Store})
   assert(RavenPlan::Dist2(q,feature)>RavenPlan::Sq(1200.));
 }
 const std::vector<RavenPlan::Plot> plots{reserve};
 RavenPlan::Streets roads(plots);
 assert(roads.Arteries());
 const auto plants=RavenPlan::Gardens(plots,roads.lanes);
 for(const auto& tree:plants)assert(!RavenPlan::Contains(reserve,tree.foot,tree.radius));
}
}
int main()
{
 static_assert(TownStables::Count==10);
 assert(!Valid(-1) && !Valid(Count));
 assert(ShopAt(0.,0.,std::numeric_limits<double>::quiet_NaN())==-1);
 for(int i=0;i<Count;++i)access(i);
 for(int i=0;i<Frontier::Count;++i)regional(i);
 local();
 std::cout<<"Ten stables passed access, horse clearance, shop trigger and placement checks.\n";
}
