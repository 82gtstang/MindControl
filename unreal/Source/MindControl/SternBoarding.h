#pragma once
#include <cmath>
#include "CryptSkills.h"

// State is local to the climber. It never grants the helm, changes the
// patrol timer or claims the vessel. Distances passed here are world cm.
namespace SternBoarding
{
// Balance is already in the player's earned skill ranks. Keep the same
// odds in both HUDs and during the single roll made for each ascent.
static_assert(CryptSkills::MaxRank==50);
inline constexpr int chance(int balanceRank)
{
 return 50+(balanceRank<0?0:balanceRank>CryptSkills::MaxRank?CryptSkills::MaxRank:balanceRank);
}
inline int chance(const CryptSkills::Training& skills)
{
 return chance(skills.Ranks[static_cast<int>(CryptSkills::Id::Balance)]);
}
inline bool atFoot(double forward,double lateral,double height)
{
 // Approach from astern or from the side, never through the transom.
 return forward<=52. && forward*forward+lateral*lateral<=210.*210. &&
        height>=-150. && height<=105.;
}
inline bool atHead(double forward,double lateral,double height)
{
 return forward*forward+lateral*lateral<=145.*145. && std::abs(height)<=40.;
}
struct Passage
{
 int slot=-1;
 int direction=0;
 bool quiet=false;
 bool missed=false;
 bool slipping() const {return missed && direction<0;}
 double progress=0.,approach=0.;
 bool active() const {return slot>=0;}
 bool climbing() const {return direction!=0;}
 // Roll from 1 to 100 inclusive at the foot of the ladder, never per
 // tick or per rung. A normal descent is always safe, even at rank zero.
 void start(int number,bool up,int successPercent,int roll)
 {
  missed=up && roll>successPercent;
  slot=number;
  direction=up?1:-1;
  if(up)quiet=true;
  progress=up?0.:1.;
  approach=0.;
 }
 void clear(){*this=Passage{};}
 void advance(double dt,double duration)
 {
  if(!climbing() || !(dt>0.) || !(duration>0.) || !std::isfinite(dt))return;
  // Ease the capsule to the rope before moving rung by rung.
  if(approach<1.)
  {
   const double remain=(1.-approach)*.29;
   if(dt<remain){approach+=dt/.29;return;}
   approach=1.;
   dt-=remain;
  }
  progress+=direction*dt/duration*(slipping()?2.5:1.);
  // Slip before reaching the deck. Even a long tick cannot skip this turn.
  if(missed && direction>0 && progress>=.24)
  {
   progress=.24;
   direction=-1;
  }
  if(progress>=1.)progress=1.;
  if(progress<=0.)progress=0.;
 }
 double grip() const {return approach*approach*(3.-2.*approach);}
 bool arrived() const {return climbing() && approach>=1. && (direction>0?progress>=1.:progress<=0.);}
 void land()
 {
  if(direction<0)clear();
  else direction=0;
 }
};
}
