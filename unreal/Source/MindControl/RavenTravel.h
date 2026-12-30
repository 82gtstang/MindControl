#pragma once
#include "RavenCitadelPlan.h"
#include <algorithm>

namespace RavenTravel
{
constexpr int Count=sizeof(RavenCitadel::LiftStops)/sizeof(RavenCitadel::LiftStops[0]);
inline bool HighChart(double x,double y,double z)
{
 return z>RavenCitadel::First-100. && x>=-80500. && x<=23200. && y>=-82000. && y<=85000.;
}
inline int AtLift(double x,double y,double feet)
{
 for(int i=0;i<Count;++i)
 {
  const auto& pad=RavenCitadel::LiftStops[i];
  if(std::abs(feet-pad.z)<48. && RavenPlan::Sq(pad.x-x)+RavenPlan::Sq(pad.y-y)<=185.*185.) return i;
 }
 return -1;
}
struct Box
{
 double x,y,w,h;
 bool hit(double u,double v)const{return u>=x && v>=y && u<x+w && v<y+h;}
};
struct Panel
{
 double x,y,w,h;
 Panel(double width,double height)
 {
  w=std::min(.90*width,1.27*height);h=.925*height;
  x=(width-w)*.5;y=(height-h)*.5;
 }
 Box row(int i) const
 {
  constexpr int rows=(Count+1)/2;
  const double pitch=h*.815/rows;
  return {x+w*(.029+.482*(i/rows)),y+h*.158+pitch*(i%rows),w*.46,pitch*.91};
 }
 Box close() const{return {x+w*.795,y+h*.027,w*.174,h*.097};}
 int choice(double u,double v)const
 {
  if(close().hit(u,v))return Count;
  for(int i=0;i<Count;++i)if(row(i).hit(u,v))return i;
  return -1;
 }
};

// The entrance closes only once the whole capsule is well inside. The
// loose stone can always be moved from within, even with empty pockets.
struct Cell
{
 bool locked=false,opened=false;
 bool update(bool inside,bool trigger)
 {
  const bool was=locked;
  if(!inside)locked=false;
  else if(!opened && trigger)locked=true;
  return was!=locked;
 }
 bool push(bool reachable)
 {
  if(opened || !reachable)return false;
  opened=true;
  return true;
 }
};
}
