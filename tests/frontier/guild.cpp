#include "GuildSites.h"
#include "StableSites.h"
#include <cassert>
#include <iostream>
#include <limits>

namespace
{
using namespace GuildHall;
using Frontier::Point;
constexpr double Radius=42.;
void access(int index)
{
 const auto s=Location(index);
 const auto query=[&](double x,double y,double height=96.)
 {
  const auto p=s.at(x,y);
  return DeskAt(p.x,p.y,s.ground+height);
 };
 assert(Frontier::Span(Marker(index),s.at(Panel.x,Panel.y))<.001);
 assert(query(460.,ClerkY)==index && query(460.,BoardY)==index);
 assert(query(500.,0.)==index && query(500.,-565.)==index);
 assert(query(500.,ClerkY,190.)==index && query(500.,ClerkY,300.)==-1);
 assert(query(500.,ClerkY,-80.)==-1 && query(500.,-600.)==-1);
 assert(query(500.,140.)==-1 && query(640.,ClerkY)==-1);
 assert(query(0.,0.)==-1 && query(260.,BoardY)==-1 && query(260.,ClerkY)==-1);
 assert(query(-450.,BoardY)==-1);
 assert(Paving.z+Paving.dz*.5==GuildHall::Step && GuildHall::Step<45.);
 // Sweep an 84 cm player down the hall's door path, then across the
 // counter and board. The clerk cannot be walked through from the rear.
 assert(ClerkSpace.x==ClerkX && ClerkSpace.y==ClerkY && ClerkSpace.dz>45.);
 for(auto b:{Counter,ClerkSpace,Panel})
 {
  assert(b.y+b.dy*.5<=-140.);
  assert(b.x-b.dx*.5>=Paving.x-Paving.dx*.5);
  const auto clear=[&](double x,double y)
  {
   const double dx=std::max(0.,std::abs(x-b.x)-b.dx*.5);
   const double dy=std::max(0.,std::abs(y-b.y)-b.dy*.5);
   return std::hypot(dx,dy)>Radius;
  };
  for(int x=0;x<950;x+=5)for(int y=-90;y<=90;y+=15)assert(clear(x,y));
  for(int x=440;x<=615;x+=5)for(int y=-555;y<=0;y+=5)
  {
   assert(clear(x,y) && query(x,y)==index);
   const auto p=s.at(x,y);
   assert(TownStables::ShopAt(p.x,p.y,s.ground+96.)==-1);
  }
 }
}

void regional(int index)
{
 using namespace Frontier::Borough;
 const auto s=Location(index);
 const auto town=Frontier::Towns[index].center;
 const auto& plan=Plan(index);
 int halls=0;
 for(const auto& lot:plan.lots)
 {
  if(lot.kind!=Guild)continue;
  ++halls;
  const auto p=s.at(-Models[Guild].halfDepth,0.);
  assert(Frontier::Span({p.x-town.x,p.y-town.y},lot.base)<.001);
  assert(Frontier::Span(lot.front,s.front)<.001);
 }
 assert(halls==1);
 for(int x=190;x<=650;x+=10)for(int y=-585;y<=5;y+=10)
 {
  const auto p=s.at(x,y);
  assert(Frontier::Elevation(p)==s.ground);
  const Point local{p.x-town.x,p.y-town.y};
  assert(Frontier::Span(p,TownStables::Marker(index))>1300.);
  for(int k=0;k<Sellers;++k)
  {
   const auto booth=Frontier::Borough::Counter(index,k);
   assert(Frontier::Span(local,Shift(booth.at,booth.front,-11.))>290.+Radius);
  }
  for(const auto& lot:plan.lots)
  {
   const double dx=local.x-lot.base.x,dy=local.y-lot.base.y;
   const auto& house=Models[lot.kind];
   assert(std::abs(dx*lot.front.x+dy*lot.front.y)>house.halfDepth+Radius ||
          std::abs(dy*lot.front.x-dx*lot.front.y)>house.halfWidth+Radius);
   if(lot.kind>=Guild)assert(Frontier::Span(local,ShopSign(lot))>Radius+22.);
  }
  for(const auto& plant:plan.garden)
  {
   if(plant.tree)assert(Frontier::Span(local,plant.at)>Ford::Radius[plant.kind]*plant.scale+Radius);
   if(!plant.tree && x>=305)assert(Frontier::Span(local,plant.at)>145.);
  }
 }
}
void raven()
{
 const auto center=RavenPlan::Guild;
 const auto original=Location(Raven);
 // Mirror the four entrance normals and offsets examined by DetectDoor.
 // Check that no stale interaction area remains when the mesh turns.
 for(Point front:{Point{0.,-1.},Point{0.,1.},Point{1.,0.},Point{-1.,0.}})
 for(int offset=-120;offset<=120;offset+=40)
 {
  const Site main{{center.x,center.y},front,-20.};
  const auto door=main.at(590.,offset),outside=main.at(930.,offset);
  SetRavenDoor(door,outside,main.ground);
  const auto s=Location(Raven);
  assert(Frontier::Span(s.front,front)<.001);
  access(Raven);
  const auto plot=RavenReservation();
  for(int x=190;x<=650;x+=20)for(int y=-580;y<=0;y+=20)
  {
   const auto p=s.at(x,y);
   RavenPlan::Point q{p.x,p.y};
   if(y<=-80)assert(RavenPlan::Contains(plot,q,0.));
   assert(!RavenPlan::InChannel(q,1150.) && !RavenPlan::BesideWall(q,150.));
   for(auto home:RavenPlan::Homes)assert(RavenPlan::Dist2(q,home.pos)>RavenPlan::Sq(1030.));
   for(int k=0;k<8;++k)assert(RavenPlan::Dist2(q,RavenPlan::Merchant(k))>RavenPlan::Sq(350.));
   for(auto shop:RavenPlan::Shops)assert(RavenPlan::Dist2(q,shop)>RavenPlan::Sq(1200.));
   for(auto site:{RavenPlan::Store,RavenPlan::Inn,RavenPlan::Temple,RavenPlan::Pub})
    assert(RavenPlan::Dist2(q,site)>RavenPlan::Sq(1280.));
  }
 }
 RavenDoor=original;
 SetRavenDoor({0.,0.},{0.,0.},0.);
 assert(Frontier::Span(original.door,Location(Raven).door)==0.);
 std::vector<RavenPlan::Plot> plots{{{center.x-826.,center.y-635.},{center.x+826.,center.y+635.}},
                                   TownStables::RavenReservation()};
 RavenPlan::Streets roads(plots);
 assert(roads.Arteries());
 const auto outside=original.at(340.,0.);
 assert(roads.Link({original.door.x,original.door.y},{outside.x,outside.y}));
 plots.push_back(RavenReservation());
 for(const auto& plant:RavenPlan::Gardens(plots,roads.lanes))
  assert(!RavenPlan::Contains(plots.back(),plant.foot,plant.radius));
}
}

int main()
{
 static_assert(Count==9 && Raven==8);
 assert(!Valid(-1) && !Valid(Count));
 const auto p=Location(0).at(480.,ClerkY);
 assert(DeskAt(p.x,p.y,std::numeric_limits<double>::quiet_NaN())==-1);
 assert(DeskAt(std::numeric_limits<double>::infinity(),p.y,Frontier::TownZ+96.)==-1);
 for(int i=0;i<Frontier::Count;++i){access(i);regional(i);}
 raven();
 std::cout<<"All nine guilds passed access, sign, shop, stable and entrance orientation checks.\n";
}
