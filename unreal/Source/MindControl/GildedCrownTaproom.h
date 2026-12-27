#pragma once
#include <algorithm>
#include <cmath>

namespace CrownService
{
 // One bartender, two taps and one place on the counter for each server.
 // The animation and mug use the same timeline, even during slow frames.
 enum class Order { Empty, Requested, Filling, Ready };
 struct Taproom
 {
  enum class Work { Idle, Moving, Drawing };
  Order orders[2]={Order::Empty,Order::Empty};
  Work work=Work::Idle;
  bool station=false, next=false;
  double y=-318.,time=0.;
  static constexpr double PourStart=1.25, PourEnd=3., Lift=3.45, SetDown=4.65, Finish=5.5;
  static constexpr double Travel=2.7, WalkEnd=6.5, RailX=476., RailZ=96.;
  static constexpr double lane(bool east) { return east?-118.:-318.; }
  static double ease(double u)
  {
   u=std::clamp(u,0.,1.);
   return u*u*(3.-2.*u);
  }
  void request(bool east)
  {
   if(orders[east]==Order::Empty) orders[east]=Order::Requested;
  }
  bool collect(bool east)
  {
   if(orders[east]!=Order::Ready) return false;
   orders[east]=Order::Empty;
   return true;
  }
  void start()
  {
   work=Work::Drawing;
   time=0.;
   orders[station]=Order::Filling;
  }
  void advance(double dt)
  {
   if(work==Work::Idle)
   {
    if(orders[next]!=Order::Requested && orders[!next]!=Order::Requested) return;
    const bool target=orders[next]==Order::Requested ? next : !next;
    next=!target;
    if(target==station) start();
    else
    {
     station=target;
     time=0.;
     work=Work::Moving;
    }
   }
   time+=std::clamp(dt,0.,.12);
   if(work==Work::Moving)
   {
    y=lane(!station)+(lane(station)-lane(!station))*ease(time/Travel);
    if(time>=Travel) start();
   }
   else
   {
    if(time>=SetDown && orders[station]==Order::Filling) orders[station]=Order::Ready;
    if(time>=Finish){ work=Work::Idle; time=0.; }
   }
  }
  double poseTime() const
  {
   if(work!=Work::Moving) return time;
   const double phase=std::fmod(3.*ease(time/Travel),1.);
   return station ? Finish+phase : WalkEnd-phase;
  }
  struct Draw
  {
   double x, offsetY, z, lever, stream, fill;
  };
  Draw sample() const
  {
   const double t=work==Work::Drawing ? time : 0.;
   const double u=std::clamp((t-Lift)/(SetDown-Lift),0.,1.);
   const double place=ease(u);
   const double pull=ease((t-.95)/.30)*(1.-ease((t-PourEnd)/.30));
   const double flow=ease((t-PourStart)/.09)*(1.-ease((t-PourEnd+.09)/.09));
   return {505.+(RailX-505.)*place,-20.*(1.-place),97.-place+28.*u*(1.-u),
           pull,flow,std::clamp((t-PourStart)/(PourEnd-PourStart),0.,1.)};
  }
 };
}
