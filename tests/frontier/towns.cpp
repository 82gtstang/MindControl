#include "FrontierTownPlan.h"
#include <cassert>
#include <iostream>

using namespace Frontier;
using namespace Frontier::Borough;

namespace
{
double project(Point a,Point b) {return a.x*b.x+a.y*b.y;}
struct Footprint
{
 Point origin,axis;
 double length,width;
 double extent(Point v) const
 {
  return length*std::abs(project(axis,v))+width*std::abs(project(Right(axis),v));
 }
 bool clear(const Footprint& other,double gap) const
 {
  for(Point v:{axis,Right(axis),other.axis,Right(other.axis)})
   if(std::abs(project(origin,v)-project(other.origin,v))>extent(v)+other.extent(v)+gap)
    return true;
  return false;
 }
};
Footprint shape(Lot lot)
{
 const auto& model=Models[lot.kind];
 return {lot.base,lot.front,model.halfDepth,model.halfWidth};
}
Footprint shape(Lane lane)
{
 return {Shift(lane.start,lane.axis,.5*lane.length),lane.axis,.5*lane.length,.5*lane.width};
}
}

int main()
{
 for(int town=0;town<Count;++town)
 {
  const auto& plan=Plan(town);
  int homes=0,avenues=0,paths=0;
  bool buildings[Types]{},trees[Ford::Trees]{},shrubs[Ford::Shrubs]{};
  const auto doorLot=InnLot(town);
  const auto entry=InnApproach(town);
  const auto origin=Towns[town].center;
  const Point arrival{entry.x-origin.x,entry.y-origin.y};
  const Footprint hero{arrival,doorLot.front,60.,60.};
  assert(Elevation(entry)==TownZ);
  int inns=0;
  for(const auto& lot:plan.lots)
  {
   assert(shape(lot).clear(hero,60.));
   if(lot.kind==Inn)
   {
    ++inns;
    assert(Span(doorLot.base,lot.base)<.001 && Span(doorLot.front,lot.front)<.001);
    assert(Span(arrival,ShopSign(lot))>200.);
   }
   buildings[lot.kind]=true;
   homes+=lot.kind<Temple;
   const auto box=shape(lot);
   bool accessible=false;
   for(const auto& other:plan.lots)
    if(&lot!=&other) assert(box.clear(shape(other),130.));
   for(const auto& road:plan.roads)
   {
    if(road.kind!=Path) assert(box.clear(shape(road),80.));
    else if(!box.clear(shape(road),0.))
    {
     const auto end=Shift(road.start,road.axis,road.length);
     const auto door=Shift(lot.base,lot.front,box.length-175.);
     assert(std::hypot(end.x-door.x,end.y-door.y)<.001);
     assert(!accessible);
     accessible=true;
    }
   }
   assert(accessible);
   for(double side:{-1.,1.}) for(double front:{-1.,1.})
   {
    const auto corner=Shift(Shift(lot.base,lot.front,front*box.length),Right(lot.front),side*box.width);
    assert(std::hypot(corner.x,corner.y)<14500.);
    const auto& center=Towns[town].center;
    assert(Elevation({center.x+corner.x,center.y+corner.y})==TownZ);
   }
  }
  for(const auto& road:plan.roads)
  {
   const auto box=shape(road);
   avenues+=road.kind==Avenue;
   if(road.kind==Path)
   {
    ++paths;
    bool linked=std::hypot(road.start.x,road.start.y)<1950.;
    for(const auto& ring:plan.roads)
     if(ring.kind==Crescent && !box.clear(shape(ring),0.)) linked=true;
    assert(linked);
   }
   for(const auto& plant:plan.garden)
    assert(box.clear({plant.at,{1,0},0,0},plant.tree?80.:75.));
   for(const auto& sign:plan.signs)
   {
    assert(box.clear({sign.foot,sign.front,25,188},45.));
    assert(box.clear({SquareLamp(sign.front),sign.front,21,21},45.));
    assert(box.clear({OuterLamp(sign.front),sign.front,21,21},45.));
   }
   for(const auto& lot:plan.lots)
    if(lot.kind>=Guild) assert(box.clear({ShopSign(lot),lot.front,21,21},45.));
  }
  assert(inns==1);
  for(const auto& plant:plan.garden) assert(Span(arrival,plant.at)>150.);
  assert(paths==int(plan.lots.size()) && homes>=20 && avenues==8 && plan.signs.size()==8);
  for(const auto& plant:plan.garden)
  {
   assert(std::hypot(plant.at.x,plant.at.y)<14500.);
   if(plant.tree) trees[plant.kind]=true;
   else shrubs[plant.kind]=true;
   for(const auto& lot:plan.lots)
    assert(shape(lot).clear({plant.at,{1,0},0,0},plant.tree?Ford::Radius[plant.kind]*plant.scale:75.));
  }
  for(const auto& sign:plan.signs)
   for(const auto& lot:plan.lots)
   {
    assert(shape(lot).clear({SquareLamp(sign.front),sign.front,21,21},65.));
    assert(shape(lot).clear({OuterLamp(sign.front),sign.front,21,21},65.));
   }
  for(bool present:buildings) assert(present);
  for(bool present:trees) assert(present);
  for(bool present:shrubs) assert(present);
  bool herbs=false;
  for(int slot=0;slot<Sellers;++slot)
  {
   const auto seller=Counter(town,slot);
   assert(seller.staff>=0 && seller.staff<8);
   const auto& center=Towns[town].center;
   assert(InMarket(center.x+seller.at.x,center.y+seller.at.y));
   herbs|=seller.staff==2 || seller.staff==4;
   // Both the walking lanes and a trading position 190 cm in front of
   // the vendor must be clear of the canopy supports and the fountain.
   assert(std::hypot(seller.at.x,seller.at.y)-160.>1030.+84.+75.);
   const auto customer=Shift(seller.at,seller.front,190.);
   assert(std::hypot(customer.x,customer.y)>1100.);
  }
  assert(herbs);
  std::cout<<"town "<<town<<" | "<<homes<<" cottages, "<<plan.lots.size()-homes
           <<" landmarks, "<<plan.garden.size()<<" plants, "<<paths<<" front paths\n";
 }
}
