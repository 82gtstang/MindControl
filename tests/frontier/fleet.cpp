#include "FleetPlan.h"
#include "FrontierPlan.h"
#include "NavalPlan.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <algorithm>

using namespace FleetPlan;
namespace
{
void checkFlagship()
{
 // Lay the cloth flat to detect pinched seams, mirror errors and gaps.
 const auto unroll=[](double u,double v){return V{0.,u,-v};};
 double area=0.,inlay[2]={};
 int red=0,dark=0;
 BlackFlag(unroll,[&](V a,V b,V c,V d,V paint,Finish finish)
 {
  const double first=(b-a).cross(c-a).x,second=(c-a).cross(d-a).x;
  assert(first>0. && second>0. && finish==Cloth);
  const double patch=.5*(first+second);
  area+=patch;
  if(paint.x>.90 && paint.y>.78) inlay[a.y+b.y+c.y+d.y>0.]+=patch;
  if(paint.x>.28 && paint.y<.05) ++red;
  if(paint.x<.05) ++dark;
 });
 assert(std::abs(area-2.)<1.e-8 && std::abs(inlay[0]-inlay[1])<1.e-8);
 assert(inlay[0]>.18 && inlay[0]<.25 && red>0 && dark>0);
}

void checkClimb(int ship)
{
 const double size=CrewPlan::scale(ship),height=Stern(ship);
 constexpr double radius=42.,half=96.;
 const auto at=[&](double t){return LadderPath(ship,t,size,half,radius);};
 const V bottom=at(0.),crest=at(LadderRiseEnd),top=at(1.);
 assert(bottom.z==0. && bottom.y==LadderY && (at(-.1)-bottom).squared()==0.);
 assert(std::abs((LadderX-bottom.x)*size-radius-5.)<1.e-6);
 assert((at(1.1)-top).squared()==0. && top.x>-922.+radius/size && top.x<-523.-radius/size);
 assert(std::abs((top.z-height)*size-half-2.)<1.e-6 && top.z<crest.z);
 assert(LadderTime(ship,size)>0.);
 // Sample both phases, including the instant the feet clear the transom.
 // The same curve supports descending, so it has to join without a snap.
 V previous=bottom;
 for(int i=1;i<=1000;++i)
 {
  const double t=i/1000.;
  const V p=at(t);
  assert((p-previous).squared()*size*size<4.5);
  assert(p.y-radius/size>LadderLow+7. && p.y+radius/size<LadderHigh-7.);
  assert(std::abs(p.y)>17.+radius/size); // mizzen and rudder
  if(t<LadderRiseEnd)
   assert(p.z>=previous.z && p.x+radius/size<LadderX);
  else
   assert(p.x>=previous.x && p.z>=height+half/size);
  previous=p;
 }
}

struct Boarding
{
 int ship;
 int faces=0;
 double lowest=1000.,highest=-1000.;
 void measure(V a,V b,V c,V d,Finish finish)
 {
  const double size=CrewPlan::scale(ship);
  const V middle=(a+b+c+d)*.25;
  // Opposite corners of each tread are a full hand span apart. No
  // adjacent post, wall panel or cap should bridge the opening above.
  if(finish==Timber && std::abs(middle.x-LadderX)<3./size &&
     std::abs(middle.y-LadderY)<.01 && std::abs(std::abs(c.y-a.y)*size-68.)<.01)
  {
   ++faces;
   lowest=std::min(lowest,middle.z*size);
   highest=std::max(highest,middle.z*size);
  }
  if(std::abs(middle.x+930.)<32. && middle.z>Stern(ship)+18./size)
   assert(std::abs(middle.y-LadderY)>42./size);
 }
 void check() const
 {
  const double step=LadderRungStep(ship);
  assert(faces%4==0 && faces>=44);
  assert(std::abs(lowest)<step && highest>Stern(ship)*CrewPlan::scale(ship)-step);
  assert(std::abs(highest-lowest-4.-step*(faces/4-1))<.01);
 }
};

struct Castle
{
 double height,area=0.;
 int rail=0;
 void measure(V a,V b,V c,V d,Finish finish)
 {
  if(finish==Timber && a.z==height && b.z==height && c.z==height && d.z==height)
  {
   const double patch=((b-a).cross(c-a).z+(c-a).cross(d-a).z)*.5;
   assert(patch>0.);
   area+=patch;
  }
  if(std::abs(a.y)>100. && a.z>=height+75. && a.z<=height+135.) ++rail;
 }
};

struct Station
{
 int sectors=0;
 double area=0.;
 void measure(V a,V b,V c,V d,double x,double side)
 {
  const double height=Deck+NavalPlan::Height;
  for(V p:{a,b,c,d})
  {
   const double r=std::hypot(p.x-x,p.z-height);
   assert(std::abs(r-NavalPlan::Radius)<1.e-6 || std::abs(r-21.)<1.e-6);
  }
  const double patch=((b-a).cross(c-a).y+(c-a).cross(d-a).y)*.5*side;
  assert(patch>0.); // each barrel lip faces out of its own side
  area+=patch;
  ++sectors;
 }
};
}
int main()
{
 checkFlagship();
 static_assert(Merchant==4+std::size(Frontier::Ports));
 static_assert(std::size(Pennants)==Merchant+1);
 static_assert(Deck==139.);
 static_assert(NavalPlan::Stations[0]==-185. && NavalPlan::Stations[1]==235.);
 static_assert(NavalPlan::Lip==342. && NavalPlan::Height==92.);
 assert(Footing[1].aft<-375. && Footing[1].fore>-375.);
 for(int ship=0;ship<=Merchant;++ship)
 {
  checkClimb(ship);
  Boarding boarding{ship};
  Castle stern{Stern(ship)},bow{Bow(ship)};
  assert(stern.height>=Deck+200. && bow.height>=Deck+120.);
  if(Carrack(ship)) assert(stern.height>400.);
  if(Patrol(ship)) assert(bow.height>350.);
  Station guns[2][2]{};
  int shot[2]{};
  int triangles=0,cloth=0,lamps=0,deck=0;
  double top=0.,bottom=0.;
  const auto check=[&](V a,V b,V c,V d,V color,Finish finish)
  {
   ++triangles;
   assert((b-a).cross(c-a).squared()>.001);
   if((c-d).squared()!=0.)
   {
    ++triangles;
    assert((c-a).cross(d-a).squared()>.001);
   }
   assert(color.x>=0. && color.x<=1. && color.y>=0. && color.y<=1. && color.z>=0. && color.z<=1.);
   if(finish==Cloth) ++cloth;
   if(finish==Lantern) ++lamps;
   if(finish==Timber && a.z==Deck && b.z==Deck && c.z==Deck && d.z==Deck) ++deck;
   if(a.x<-500.) stern.measure(a,b,c,d,finish);
   if(a.x<-890.) boarding.measure(a,b,c,d,finish);
   if(a.x>500.) bow.measure(a,b,c,d,finish);
   if(finish==Hardware && std::abs(a.y)==NavalPlan::Lip && a.y==b.y && b.y==c.y && c.y==d.y)
   {
    const int bank=a.y>0.,slot=a.x>0.;
    guns[bank][slot].measure(a,b,c,d,NavalPlan::Stations[slot],bank?1.:-1.);
   }
   if(finish==Hardware && (c-d).squared()==0. && std::abs(a.x+80.)<35. &&
      std::abs(std::abs(a.y)-150.)<25. && a.z>=Deck+6. && a.z<Deck+43.)
    ++shot[a.y>0.];
   for(const auto p:{a,b,c,d})
   {
    assert(std::isfinite(p.squared()));
    if(p.z<=Deck)
    {
     assert(std::abs(p.x)<950. && std::abs(p.y)<305.);
     const double limit=-20.-215.*std::sqrt(1.-p.x*p.x/(950.*950.));
     assert(p.z>=limit);
    }
    if(p.z>Deck && p.z<333.)
     assert(std::hypot(p.x+375.,p.y)>60.);
    top=std::max(top,p.z);
    bottom=std::min(bottom,p.z);
   }
  };
  Build(ship,check);
  boarding.check();
  assert(stern.area>150000. && bow.area>95000. && stern.rail>12 && bow.rail>12);
  for(int bank=0;bank<2;++bank)
  {
   assert(shot[bank]>=8*20);
   for(const auto& gun:guns[bank])
   {
    // Projected area of the complete octagonal ring around the bore.
    const double expected=std::sqrt(8.)*(21.*21.-NavalPlan::Radius*NavalPlan::Radius);
    assert(gun.sectors==8 && std::abs(gun.area-expected)<1.e-6);
   }
  }
  assert(top>1500. && bottom<-185.);
  assert(cloth>500 && lamps>0 && deck>=10 && triangles<11000);
  std::cout<<"Ship "<<ship<<" has "<<triangles<<" triangles and "<<cloth<<" sail panels.\n";
 }
}
