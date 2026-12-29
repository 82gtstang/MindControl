#pragma once
#include <algorithm>
#include <cmath>

namespace TravelCamera
{
 // Yaw in degrees. Keep the input axes fixed in the world during a push.
 // Rotating those axes with the auto-follow would turn a held stick in circles.
 struct Follow
 {
  double returnOffset=0.,anchor=0.,lastView=0.,lastStick=0.,lookTime=0.;
  bool held=false;

  static double wrap(double angle){return std::remainder(angle,360.);}
  void reset(){*this=Follow{};}
  void manualLook(){lookTime=.65;}

  double basis(double view) const
  {
   // Only rotation contributed by the player since the last update steers
   // the input axes. Slide and Roll query this same heading at button-down.
   return held?wrap(anchor+returnOffset+wrap(view-lastView)):view;
  }

  double update(double view,double right,double forward,double dt,bool canTurn=true)
  {
   dt=std::clamp(dt,0.,1./15.);
   const bool looking=lookTime>0.;
   lookTime=std::max(0.,lookTime-dt);
   const double length=std::hypot(right,forward);
   if(length<=.055)
   {
    held=false;
    return view;
   }

   const double stick=std::atan2(right,forward)*57.29577951308232;
   anchor=held?wrap(anchor+wrap(view-lastView)):view;
   returnOffset=0.;
   if(!held)
   {
    held=true;
    lastStick=stick;
   }
   else
   {
    // Rolling the stick back toward twelve o'clock after a turn should
    // carry on down the new road. Absorb the turn the camera already made.
    const double change=wrap(stick-lastStick);
    if(change*lastStick<0.)
    {
     const double portion=std::clamp(-change/lastStick,0.,1.);
     const double turned=std::clamp(wrap(view-anchor)/lastStick,0.,1.);
     returnOffset=portion*turned*lastStick;
    }
    // Apply small corrections continuously without accumulating thumb tremor.
    if(std::abs(change)>=12. || std::abs(stick)<.05)
    {
     anchor=wrap(anchor+returnOffset);
     lastStick=stick;
     returnOffset=0.;
    }
   }

   lastView=view;
   if(!canTurn || looking || length<.11 || dt<=0.)return view;
   const double error=wrap(anchor+returnOffset+stick-view);
   if(std::abs(error)<.05)return view;
   const double limit=260.*dt;
   const double step=std::clamp(error*(1.-std::exp(-10.*dt)),-limit,limit);
   lastView=wrap(view+step);
   return lastView;
  }
 };
}
