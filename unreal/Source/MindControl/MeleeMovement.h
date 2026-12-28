#pragma once
#include "CryptSkills.h"
#include <cmath>

namespace MeleeMovement
{
 using Id=CryptSkills::Id;
 constexpr bool isMove(int index){return index==int(Id::Slide) || index==int(Id::Roll);}
 struct Heading {double x,y;};
 // Camera basis and velocity are in world space. Lock the heading on press
 // so steering the camera mid-roll cannot jerk the character sideways.
 inline Heading direction(double right,double forward,Heading view,Heading velocity,Heading facing)
 {
  double magnitude=std::hypot(right,forward);
  if(magnitude>.055)
   return {(forward*view.x-right*view.y)/magnitude,(forward*view.y+right*view.x)/magnitude};
  magnitude=std::hypot(velocity.x,velocity.y);
  if(magnitude>10.)return {velocity.x/magnitude,velocity.y/magnitude};
  return facing;
 }
 struct Travel
 {
  float duration,distance,cost;
  float start,peak,brake,end;
  // Linear ramps to and from full speed. The area of the trapezoid is
  // the fraction of the clip spent moving at the equivalent peak speed.
  constexpr float speed() const {return 2.f*distance/(duration*(end-start+brake-peak));}
 };
 constexpr Travel motion(Id id)
 {
  return id==Id::Slide ? Travel{.90f,365.f,16.f,.07f,.22f,.54f,.89f} :
                         Travel{.80f,285.f,18.f,.09f,.28f,.70f,.91f};
 }
}
