#pragma once
#include <cmath>

namespace NavalPlan
{
 // Local offsets are also used by the ship mesh. The bow is +X, starboard +Y.
 inline constexpr double Stations[]={-185.,235.};
 inline constexpr double Lip=342.,Height=92.,Reload=2.6,Stun=7.;
 inline constexpr double Speed=6000.,Gravity=980.,Range=16500.,Radius=10.;
 inline constexpr double Lift=1320.;
 inline constexpr bool InArc(double forward,double outward)
 {
  return outward>Lip && (forward<0.?-forward:forward)<=.625*outward
         && forward*forward+outward*outward<=Range*Range;
 }

 // Solve for the positive intercept with a ship on a steady course.
 // Gravity acts only on height. Unassisted rounds land about 170 m out.
 struct Solution { double along,outward,up; };
 inline Solution Aim(double along,double outward,double driftX,double driftY,double dz)
 {
  if(!std::isfinite(along) || !std::isfinite(outward) || !std::isfinite(driftX) || !std::isfinite(driftY) || !std::isfinite(dz)) return {0.,Speed,Lift};
  const double d2=along*along+outward*outward;
  const double dot=along*driftX+outward*driftY;
  const double diff=Speed*Speed-driftX*driftX-driftY*driftY;
  if(outward<=0. || diff<=0.) return {0.,Speed,Lift};
  const double t=(dot+std::sqrt(dot*dot+diff*d2))/diff;
  if(t<.06 || t>3.3) return {0.,Speed,Lift};
  return {along/t+driftX,outward/t+driftY,dz/t+Gravity*.5*t};
 }
 inline constexpr double Rise(double up,double sec){return sec*(up-.5*Gravity*sec);}
 inline double SeaTime(double up,double height)
 {
  return (up+std::sqrt(up*up+2.*Gravity*height))/Gravity;
 }
}
