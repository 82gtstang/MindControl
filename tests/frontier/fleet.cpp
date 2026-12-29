#include "FleetPlan.h"
#include "FrontierPlan.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <algorithm>

using namespace FleetPlan;
int main()
{
 static_assert(Merchant==4+std::size(Frontier::Ports));
 static_assert(std::size(Pennants)==Merchant+1);
 static_assert(Deck==139.);
 assert(Footing[1].aft<-375. && Footing[1].fore>-375.);
 for(int ship=0;ship<=Merchant;++ship)
 {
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
  assert(top>1070. && bottom<-185.);
  assert(cloth>380 && lamps>0 && deck>=10 && triangles<6000);
  std::cout<<"Ship "<<ship<<" has "<<triangles<<" triangles and "<<cloth<<" sail panels.\n";
 }
}
