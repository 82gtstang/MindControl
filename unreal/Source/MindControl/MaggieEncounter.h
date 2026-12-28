#pragma once

#include "RavenshollowPlan.h"
#include <algorithm>
#include <cmath>

// The actor and the portable animation tests share this clock. All distances
// are in centimetres relative to the trunk, with +X pointing into the gate.
namespace Maggie
{
inline constexpr RavenPlan::Point Oak{RavenPlan::Gate.x-1100.,RavenPlan::Gate.y+435.};
inline constexpr double PerchHeight=325., Cooldown=5.2, Rad=3.141592653589793/180.;
struct Vec
{
 double x=0., y=0.;
 Vec operator+(Vec p) const {return {x+p.x,y+p.y};}
 Vec operator-(Vec p) const {return {x-p.x,y-p.y};}
 Vec operator*(double k) const {return {x*k,y*k};}
 double length() const {return std::hypot(x,y);}
 Vec unit() const {const double len=length();return len<.01?Vec{0,-1}:*this*(1./len);}
 double angle() const {return std::atan2(y,x)/Rad;}
};
inline constexpr Vec Perch{0.,-128.},Base{0.,-87.};
inline Vec bound(Vec v)
{
 // The unobstructed road strip excludes the trunk, gate towers and gardens.
 return {std::clamp(v.x,-610.,610.),std::clamp(v.y,-742.,-87.)};
}
inline double smooth(double x)
{
 x=std::clamp(x,0.,1.);
 return x*x*(3.-2.*x);
}
enum Clip { Idle,Run,Attack,Perched,Drop,Ambush,DodgeL,DodgeR,Climb,Count };
inline constexpr double Length[Count]={1.8,.64,.78,2.2,.8,.88,.52,.52,1.4};
enum class Mode { Wait, Alert, Falling, Strike, Evade, Chase, Return, Ascend };
struct Target
{
 Vec at,velocity;
 bool visible=true,rooted=false,staggered=false;
};
struct Events {bool rustle=false, hit=false;};

struct Encounter
{
 Mode mode=Mode::Wait;
 Clip clip=Perched;
 Vec at=Perch,start=Perch,end=Perch;
 double z=PerchHeight,yaw=-90.,age=0.,wait=0.,active=0.,dodgeLock=0.;
 int strikes=0, side=1;

 bool hidden() const {return mode==Mode::Wait || mode==Mode::Alert;}
 double phase() const
 {
  const double f=age/Length[clip];
  return hidden() || clip==Run || clip==Idle ? f-std::floor(f):std::min(f,1.);
 }
 void enter(Mode next,Clip animation)
 {
  mode=next;clip=animation;age=0.;start=at;
 }
 void turn(double target,double dt)
 {
  yaw+=std::clamp(std::remainder(target-yaw,360.),-640.*dt,640.*dt);
 }
 void runTo(Vec goal,double speed,double dt)
 {
  const Vec dir=goal-at;
  if(dir.length()>1.) turn(dir.angle(),dt);
  at=at+dir.unit()*std::min(dir.length(),speed*dt);
 }
 void dodge(Vec hero)
 {
  const Vec toward=(hero-at).unit();
  const Vec right{-toward.y,toward.x};
  // Prefer alternating flanks, switching when boxed in against the verge.
  const auto step=[&](int sign){return bound(at+right*(165.*sign)-toward*26.);};
  if((step(side)-at).length()<108.)side=-side;
  end=step(side);
  enter(Mode::Evade,side>0?DodgeR:DodgeL);
  side=-side;
  dodgeLock=1.12;
 }
 bool evadeHit(const Target& hero,double roll)
 {
  if(!hero.visible || hero.rooted || hero.staggered)return false;
  if(mode==Mode::Evade)return age>.045 && age<.34;
  // The committed portion of a strike is a reliable punish window.
  if(mode!=Mode::Chase || dodgeLock>0. || roll>=.60)return false;
  dodge(hero.at);
  return true;
 }
 Events update(const Target& hero,double dt)
 {
  Events events;
  const double prev=age;
  age+=dt;
  wait=std::max(0.,wait-dt);
  dodgeLock=std::max(0.,dodgeLock-dt);
  const Vec offset=hero.at-at;
  const double dist=offset.length();
  const bool inRange=hero.visible && hero.at.y<-66. && hero.at.y>-785. && std::abs(hero.at.x)<715.;
  const bool engage=inRange && (hero.at-Perch).length()<545.;
  const bool retreat=!inRange || active>=5.75;
  if(!hidden())active+=dt;
  switch(mode)
  {
   case Mode::Wait:
    if(engage && wait<=0.)
    {
     events.rustle=true;
     strikes=0;active=0.;
     enter(Mode::Alert,Perched);
    }
    break;
   case Mode::Alert:
    turn(offset.angle(),dt);
    if(!inRange)
    {
     wait=1.5;
     enter(Mode::Wait,Perched);
    }
    else if(age>=.26)
    {
     // Commit to a landing point at takeoff. The player can sidestep it.
     const Vec lead=hero.velocity.unit()*std::min(hero.velocity.length()*1.06,555.);
     const Vec aim=hero.at+lead;
     end=bound(aim-(aim-at).unit()*107.);
     enter(Mode::Falling,Drop);
    }
    break;
   case Mode::Falling:
   {
    const double t=phase();
    at=start+(end-start)*t;
    z=(1.-t)*(PerchHeight+390.*t);
    if(hero.visible)turn(offset.angle(),dt);
    if(t>=1.)
    {
     if(retreat)enter(Mode::Return,Run);
     else if(dist<190. && !hero.staggered)enter(Mode::Strike,Ambush);
     else enter(Mode::Chase,Run);
    }
    break;
   }
   case Mode::Strike:
   {
    const double contact=clip==Ambush?.33:.37;
    if(age<contact-.09)turn(offset.angle(),dt);
    const bool facing=std::abs(std::remainder(offset.angle()-yaw,360.))<62.;
    if(prev<contact && age>=contact && inRange && !hero.staggered && facing && dist<=176.)events.hit=true;
    if(age>=Length[clip])
    {
     ++strikes;
     if(retreat)enter(Mode::Return,Run);
     else if(!hero.rooted && !hero.staggered)dodge(hero.at);
     else enter(Mode::Chase,Idle);
    }
    break;
   }
   case Mode::Evade:
    if(hero.rooted || hero.staggered)
    {
     // Cancel at the current spot. Resuming the old clock would jump over
     // every skipped centimetre on the first frame after a short stun.
     enter(strikes>=3 || retreat?Mode::Return:Mode::Chase,Idle);
     break;
    }
    at=start+(end-start)*smooth(phase());
    turn(offset.angle(),dt);
    if(age>=Length[clip])
    {
     if(strikes>=3 || retreat)enter(Mode::Return,Run);
     else enter(Mode::Chase,Run);
    }
    break;
   case Mode::Chase:
    if(retreat || strikes>=3){enter(Mode::Return,Run);break;}
    turn(offset.angle(),dt);
    if(hero.staggered || (hero.rooted && dist>154.))
    {
     if(clip!=Idle)enter(Mode::Chase,Idle);
    }
    else if(dist<=154.)
     enter(Mode::Strike,strikes==0?Ambush:Attack);
    else
    {
     if(clip!=Run)enter(Mode::Chase,Run);
     runTo(bound(hero.at-offset.unit()*108.),418.,dt);
    }
    break;
   case Mode::Return:
    if(hero.rooted || hero.staggered)
    {
     if(clip!=Idle)enter(Mode::Return,Idle);
     break;
    }
    if(clip!=Run)enter(Mode::Return,Run);
    runTo(Base,435.,dt);
    if((at-Base).length()<1.)
    {
     at=Base;
     enter(Mode::Ascend,Climb);
    }
    break;
   case Mode::Ascend:
   {
    const double t=phase();
    turn(t<.78?90.:-90.,dt);
    at=Base+(Perch-Base)*smooth((t-.68)/.32);
    z=PerchHeight*smooth(t/.93);
    if(t>=1.)
    {
     enter(Mode::Wait,Perched);
     yaw=-90.;
     wait=Cooldown;
    }
    break;
   }
  }
  return events;
 }
};
}
