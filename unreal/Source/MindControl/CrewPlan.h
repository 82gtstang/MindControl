#pragma once
#include "CoopPackets.h"

// Distances in centimetres. The first mainland ship owns the larger berth.
// Keep the helm and gunner clear of the mainmast, guns and raised castles.
namespace CrewPlan
{
 constexpr double scale(int ship){return ship==0?2.:1.;}
 constexpr double station(bool gunner){return gunner?111.:-375.;}
 constexpr double berth(double size){return size*1050.;}
 constexpr double side(int pier,double size)
 {
  return pier==0?(size>1.?0.:-1080.):(size>1.?1080.:0.);
 }
 constexpr double reach(double size){return berth(size)+760.;}
 constexpr bool mayFire(bool paired,bool guest){return !paired || guest;}
 constexpr bool accepts(int ship,int requested,bool guestAlive,double reload)
 {
  return ship>=0 && ship<CoopNet::ShipCount && ship==requested && guestAlive && reload<=0.;
 }
}
