#pragma once
#include "NavalPlan.h"

namespace CaptainWarning
{
 // Ship 2 is the crimson patrol. A ship under sail or an exposed boarder attracts
 // attention. Swimmers and players climbing the transom keep their cover.
 constexpr int Crimson=2, Tiles=8;
 constexpr double Duration=3.;
 // Give both crews the full warning, even at maximum closing speed.
 constexpr double Notice=NavalPlan::Range+Duration*(2080.+676.);
 constexpr double Lose=Notice+4000.;
 struct Encounter
 {
  double age=-1.;
  bool fired=false;
  int frame() const
  {
   if(age<0. || age>=Duration)return -1;
   const int i=int(age*(Tiles*Tiles)/Duration);
   return i<Tiles*Tiles?i:Tiles*Tiles-1;
  }
  void advance(bool eligible,double rangeSq,double dt)
  {
   if(!eligible || !std::isfinite(rangeSq) || rangeSq<0. || rangeSq>Lose*Lose)
   {
    *this=Encounter{};
    return;
   }
   if(age<0.)
   {
    if(rangeSq<=Notice*Notice)age=0.;
    return;
   }
   if(dt>0. && age<Duration)
   {
    // Don't skip the gesture on a long render or resume frame.
    age+=dt>.1?.1:dt;
    if(age>=Duration)age=Duration;
   }
  }
  int openingSide(double bow,double starboard,bool stunned) const
  {
   if(fired || stunned || age<Duration || !NavalPlan::InArc(bow,std::abs(starboard)))return 0;
   return starboard<0.?-1:1;
  }
 };
}
