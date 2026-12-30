#pragma once
#include <algorithm>
#include <cmath>
#include "RavenshollowPlan.h"

// Cut the mouth out of the actual heightfield. All dimensions local to
// the keep, with the last 15 m of the exit under open sky.
namespace RavenMouth
{
constexpr double Half=300.,Start=-65300.,Lip=-66500.,End=-68000.;
inline bool Cut(double x,double y)
{
 return std::abs(x)<Half && y<Start && y>End;
}
inline bool Clear(double x,double y)
{
 return std::abs(x)<1420. && y<Start+700. && y>End-1400.;
}
inline double Bank(double y)
{
 if(y>Lip) return 1380.+70.*std::clamp((Start-y)/(Start-Lip),0.,1.);
 return 780.+670.*std::clamp((y-End)/(Lip-End),0.,1.);
}
inline double Grade(double x,double y,double height)
{
 const double dx=std::max(0.,std::abs(x)-Half);
 const double dy=std::max({0.,y-Start,End-y});
 const double u=std::min(1.,std::max(dx/1100.,dy/1390.));
 return u>=1.?height:Bank(y)+(height-Bank(y))*u*u*(3.-2.*u);
}
}
