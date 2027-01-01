#pragma once
#include <algorithm>
#include <cmath>

// All guns and the mode switch use the existing action row's units. Idle
// banks keep their own load state; a swipe or a fuse belongs to one finger.
namespace GunnerLoad
{
struct Switch
{
 double x,y,w,h;
 Switch(double leftX,double rowY,double radius)
  :x(leftX-4.61*radius),y(rowY-.96*radius),w(3.38*radius),h(1.91*radius){}
 bool hit(double px,double py) const {return px>=x && px<x+w && py>=y && py<y+h;}
};

enum class Step { Load, Ram, Fuse };

struct Controls
{
 bool manual=false;
 static constexpr float Hold=.60f;
 void reset()
 {
  drop();
  banks[0]=banks[1]=Step::Load;
 }
 void cancel(int finger){if(active && owner==finger)drop();}
 void toggle(){reset();manual=!manual;}
 Step step(int side) const {return banks[side>0];}
 float progress(int side) const
 {
  const float partial=side==active?fraction:0.f;
  return (float(int(step(side)))+partial)/3.f;
 }
 // The only direct fire path is quick mode. A manual shot must finish
 // its fuse in tick(), then still goes through the normal host checks.
 int press(int side,int finger,double x,double y,double radius,float reload)
 {
  if((side!=-1 && side!=1) || finger<0 || radius<=0. || !(reload<=0.f))return 0;
  if(!manual)return side;
  if(active!=0)return 0;
  active=side;
  owner=finger;
  startX=x;startY=y;unit=radius;
  fraction=0.f;
  return 0;
 }
 bool move(int finger,double x,double y)
 {
  if(!active || owner!=finger)return false;
  const double dx=std::abs(x-startX)/unit,up=(startY-y)/unit;
  if(step(active)==Step::Ram)
  {
   const double distance=std::max(dx,up);
   fraction=std::max(fraction,float(std::min(1.,distance/.86)));
  }
  else if(dx*dx+up*up>.8*.8)drop();
  return true;
 }
 bool release(int finger,double x,double y)
 {
  if(!move(finger,x,y))return false;
  if(active)
  {
   auto& bank=banks[active>0];
   if(bank==Step::Load)bank=Step::Ram;
   else if(bank==Step::Ram && fraction>=1.f)bank=Step::Fuse;
   // A short hold leaves the rammed charge intact for another try.
   drop();
  }
  return true;
 }
 int tick(float dt,float left,float right)
 {
  if(!manual)return 0;
  if(left>0.f)banks[0]=Step::Load;
  if(right>0.f)banks[1]=Step::Load;
  if(!active)return 0;
  if((active<0?left:right)>0.f || !(dt>=0.f) || dt>Hold)
  {
   drop();
   return 0;
  }
  if(step(active)!=Step::Fuse)return 0;
  fraction=std::min(1.f,fraction+dt/Hold);
  if(fraction<1.f)return 0;
  const int side=active;
  banks[side>0]=Step::Load;
  drop();
  return side;
 }
private:
 void drop(){active=0;owner=-1;fraction=0.f;}
 Step banks[2]{};
 int active=0,owner=-1;
 double startX=0.,startY=0.,unit=1.;
 float fraction=0.f;
};
}
