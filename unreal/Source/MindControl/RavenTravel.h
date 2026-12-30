#pragma once
#include "RavenCitadelPlan.h"
#include "RavenHighStairs.h"
#include <algorithm>

namespace RavenTravel
{
constexpr int Count=sizeof(RavenCitadel::LiftStops)/sizeof(RavenCitadel::LiftStops[0]);
inline bool HighChart(double x,double y,double z)
{
 return z>RavenCitadel::First-100. && x>=-80500. && x<=23200. && y>=-82000. && y<=85000.;
}
// Use the same page and hit area inside the keep and along its lower
// battlements. Keep the town compass on the roads underneath the spans.
inline bool KeepChart(double x,double y,double z)
{
 if(z<0. || z>=RavenCitadel::First-100.) return false;
 const double dx=std::abs(x-RavenPlan::Castle.x),dy=std::abs(y);
 if(z<RavenCitadel::Inner::First) return dx<=2820. && dy<=2820.;
 if(dx<2180. && dy<2110.) return true;
 for(int i=0;i<5;++i)
 {
  constexpr double halfX[]={4030.,2560.,2465.,2810.,2065.};
  constexpr double halfY[]={5220.,3555.,3225.,3105.,2380.};
  if(std::abs(z-RavenCitadel::LiftStops[2+i].z)<280. && dx<=halfX[i] && dy<=halfY[i]) return true;
 }
 if(z>RavenCitadel::HighStairs::Roof && dx<=RavenCitadel::HighStairs::Half && y>=0. && y<=RavenCitadel::HighStairs::LastY)return true;
 return std::abs(z-RavenCitadel::Inner::Walk-96.)<300. &&
        x>=-18650. && x<=-4050. && y>=-11600. && y<=12000.;
}
// Both scales have an open central doorway, then a sideways turn on
// the terrace. A straight line to the bridge would run into a wall.
struct BridgeGuide
{
 using Point=RavenPlan::Point;
 enum Step { Stairs, HighFlight, Lift, Door, StairExit, Turn, Entry, Span, Outer };
 Step step=Stairs;
 Point target=RavenPlan::Castle;
 int index=0;
 bool high;
 double terrace() const {return high?11900.:1730.;}
 const RavenCitadel::Link& link(int i) const
 {
  return high?RavenCitadel::Links[i]:RavenCitadel::Inner::Links[i];
 }
 int count() const
 {
  return high?int(sizeof(RavenCitadel::Links)/sizeof(RavenCitadel::Link)):
              int(sizeof(RavenCitadel::Inner::Links)/sizeof(RavenCitadel::Link));
 }
 BridgeGuide(Point pos,double feet):high(feet>RavenCitadel::First-200.)
 {
  namespace S=RavenCitadel::HighStairs;
  const double localX=pos.x-RavenPlan::Castle.x;
  if((feet>S::Roof+60. && feet<S::Court-60.) ||
     (feet>=S::Court-60. && feet<S::Bridges-60. && (feet>S::Court+60. ||
       (pos.y>=S::LastY-60. && std::abs(localX)<S::Right+S::Landing))))
  {
   step=HighFlight;
   target={RavenPlan::Castle.x,high?S::Near:S::LastY};
   return;
  }
  for(const auto& stop:RavenCitadel::LiftStops)
   if(std::abs(feet-stop.z)<60.)step=Lift;
  if(std::abs(feet-(high?RavenCitadel::Walk:RavenCitadel::Inner::Walk))>160.)return;
  double nearest=1.e30;
  const auto& hall=high?RavenCitadel::Halls[1]:RavenCitadel::Inner::Halls[1];
  const bool inside=std::abs(pos.y)<hall.y+65. && std::abs(pos.x-RavenPlan::Castle.x)<hall.x;
  // From the central doorway keep the main crossing selected. The
  // narrower side entrances become candidates in their respective aisles.
  const bool central=inside || (std::abs(pos.x-RavenPlan::Castle.x)<800. && std::abs(pos.y)<RavenCitadel::Halls[0].y);
  for(int i=0;i<(central?2:count());++i)
  {
   const auto& candidate=link(i);
   // All six spans run east-west. Measure to the deck along its full
   // length so a short wing's landing cannot divert a long crossing.
   const double y=std::clamp(pos.y,std::min(candidate.a.y,candidate.b.y),std::max(candidate.a.y,candidate.b.y));
   const double d=RavenPlan::Dist2(pos,{candidate.b.x,y});
   if(d<nearest){nearest=d;index=i;}
  }
  const auto& bridge=link(index);
  const double sign=bridge.b.y<0.?-1.:1.;
  const double along=sign*pos.y;
  if(high && localX>S::Left-S::Landing && localX<S::Left+S::Half &&
     pos.y>terrace()+100. && pos.y<S::Far+S::Half)
  {
   // Clear the guarded opening before turning towards an east bridge.
   step=StairExit;
   target={RavenPlan::Castle.x+S::Turn(S::SideRuns-1),localX>S::Left-70.?S::Far:terrace()};
  }
  else if(inside)
  {
   step=Door;target={RavenPlan::Castle.x,sign*terrace()};
  }
  else if(along<std::abs(bridge.b.y) && std::abs(pos.x-bridge.b.x)>(high && index<2?850.:118.))
  {
   step=Turn;target={bridge.b.x,sign*terrace()};
  }
  else if(along<std::abs(bridge.b.y)-65.){step=Entry;target=bridge.b;}
  else if(along<std::abs(bridge.a.y)-65. && std::abs(pos.x-bridge.b.x)<(high?1582.:226.))
  {
   step=Span;target=bridge.a;
  }
  else {step=Outer;target=bridge.a;}
 }
};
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
