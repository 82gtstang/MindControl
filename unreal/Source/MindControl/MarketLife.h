#pragma once
#include "RavenshollowPlan.h"
#include <algorithm>
#include <cmath>

namespace RavenFair
{
using RavenPlan::Point;
constexpr double Tau=6.283185307179586;
constexpr int Stalls=8, Pedestrians=9, Bystanders=5;
enum class Costume { Herbalist, Weaver, Watch, Trader, Magus };
struct Performer
{
 Costume look;
 int role;
 double height,width;
};
inline constexpr Performer Staff[]={
 {Costume::Weaver,4,171.,1.04},{Costume::Trader,2,181.,1.04},{Costume::Magus,3,164.,1.12},
 {Costume::Trader,5,182.,1.16},{Costume::Herbalist,1,170.,1.},{Costume::Weaver,2,166.,1.07},
 {Costume::Trader,4,175.,.98},{Costume::Herbalist,3,163.,1.09}};
inline constexpr Performer Crowd[]={
 {Costume::Trader,3,174.,1.07},{Costume::Weaver,0,171.,.96},{Costume::Watch,0,182.,1.02},
 {Costume::Herbalist,2,164.,1.05},{Costume::Magus,3,180.,1.05},{Costume::Trader,0,164.,1.1},
 {Costume::Weaver,3,169.,1.08},{Costume::Herbalist,0,175.,1.},{Costume::Trader,2,177.,.97},
 {Costume::Watch,2,184.,1.08},{Costume::Watch,0,188.,1.},{Costume::Magus,2,181.,1.},
 {Costume::Trader,0,148.,1.21},{Costume::Weaver,3,164.,.97}};
static_assert(sizeof(Crowd)/sizeof(*Crowd)==Pedestrians+Bystanders);
struct Motion {Point at; double yaw,phase,speed;};
inline double Ease(double x) {x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);}
inline double StepPhase(double d,double h) { const double u=.375+d/(147.*h/170.);return u-std::floor(u); }
struct Journey
{
 double distance,walked,speed,turn;
 bool atWork;
};
inline Journey Commute(double clock,double length,double height)
{
 // Give retirees, children and long-distance workers their own travel time.
 const double ramp=.63, leg=std::max(2.,length/(132.*height/170.)+ramp);
 const double cycle=2.*leg+153.,t=std::fmod(clock,cycle);
 const double home=60.,arrival=home+leg,depart=arrival+64.,back=depart+leg;
 const bool returning=t>=depart;
 const double s=std::clamp(t-(returning?depart:home),0.,leg);
 const double pace=length/(leg-ramp);
 const auto lead=[=](double u){return .5*pace*(u-ramp*2./Tau*std::sin(u*Tau*.5/ramp));};
 const double d=s<ramp?lead(s):s>leg-ramp?length-lead(leg-s):pace*(s-ramp*.5);
 const double e=std::min(s,leg-s);
 const double speed=pace*(e>=ramp?1.:.5-.5*std::cos(e*Tau*.5/ramp));
 const double turn=180.*Ease((t-depart+1.42)/1.42)*(1.-Ease((t-back-.2)/1.44));
 return {returning?length-d:d,returning?length+d:d,speed,turn,t>=arrival && t<depart};
}
inline Point Front(int i) {return RavenPlan::StallFront(i);}
inline Point Behind(int i) {return RavenPlan::Merchant(i);}
inline Motion Patron(int i,double time)
{
 const auto market=RavenPlan::Market;
 if(i>=Pedestrians)
 {
  constexpr Motion spectators[]={
   {{-155.,527.},-16.,0.,0.},{{-34.,504.},158.,0.,0.},{{-110.,-535.},-78.,0.,0.},
   {{-10.,-562.},168.,0.,0.},{{441.,279.},-145.,0.,0.}};
  auto p=spectators[i-Pedestrians];p.at.x+=market.x;return p;
 }
 // Concentric counterflow footpaths. Each leg has constant speed between two cosine ramps.
 const bool outer=i>=4;
 const double direction=outer?-1.:1., radius=outer?1030.:784.;
 const double stride=radius*Tau/8., duration=outer?6.72:5.30, pause=outer?3.09:1.94;
 const double period=duration+pause,ramp=.58;
 const double clock=time+period*(outer?1.6*(i-4)+.18:2.*i)+.29*std::sin(13.*i);
 const double leg=std::floor(clock/period),s=clock-leg*period;
 const double pace=stride/(duration-ramp);
 const auto lead=[=](double t){return .5*pace*(t-ramp/3.141592653589793*std::sin(t*3.141592653589793/ramp));};
 double d=stride,v=0.;
 if(s<duration)
 {
  const double edge=std::min(s,duration-s);
  v=pace*(edge>=ramp?1.:.5-.5*std::cos(edge*Tau*.5/ramp));
  d=s<ramp?lead(s):s>duration-ramp?stride-lead(duration-s):pace*(s-.5*ramp);
 }
 const double dist=stride*leg+d;
 const double a=Tau/16.+direction*dist/radius;
 // Look towards the stalls on the outer lane and the fountain on the inner one.
 const double stop=Ease((s-duration+.08)/.74)*(1.-Ease((s-period+.80)/.76));
 const double yaw=a*360./Tau+90.*direction+stop*90.;
 return {{market.x+radius*std::cos(a),radius*std::sin(a)},yaw,StepPhase(dist,Crowd[i].height*Crowd[i].width),v};
}
// Ease around a customer standing in a walking lane. Latch one side of the
// path through the encounter, so a small player movement cannot flip the route.
struct Passing
{
 double last=-1.,offset=0.,yaw=0.,side=0.,extra=0.;
 Point previous{};
 void Apply(Motion& p,Point viewer,double seconds,double stature)
 {
  const double dt=seconds-last;
  const double r=std::sqrt(RavenPlan::Dist2(p.at,RavenPlan::Market));
  const double to=std::sqrt(RavenPlan::Dist2(p.at,viewer));
  const double across=std::sqrt(RavenPlan::Dist2(viewer,RavenPlan::Market))-r;
  const Point normal{(p.at.x-RavenPlan::Market.x)/r,p.at.y/r};
  if(to>338.) side=0.;
  if(to<=320. && side==0.) side=across>=0.?-1.:1.;
  const double aim=side*84.*Ease((300.-to)/200.)*Ease((152.-std::abs(across))/66.);
  const bool reset=last<0. || dt>.25 || dt<0.;
  if(reset) {offset=aim;yaw=0.;}
  else offset+=(aim-offset)*(1.-std::exp(-9.*dt));
  p.at.x+=offset*normal.x;
  p.at.y+=offset*normal.y;
  if(!reset && dt>0.)
  {
   const double dx=p.at.x-previous.x,dy=p.at.y-previous.y;
   const double speed=std::sqrt(dx*dx+dy*dy)/dt;
   const double heading=std::atan2(dy,dx)*360./Tau;
   const double angle=std::remainder(heading-p.yaw,360.);
   const double look=std::clamp(angle,-38.,38.)*Ease(std::min(speed,p.speed)/70.);
   yaw+=(look-yaw)*(1.-std::exp(-14.*dt));
   if(p.speed>8. && std::abs(offset)>.15)
    extra+=(speed-p.speed)*dt/(147.*stature/170.);
  }
  p.yaw+=yaw;
  p.phase+=extra;
  p.phase-=std::floor(p.phase);
  previous=p.at;
  last=seconds;
 }
};
}
