#pragma once
#include <cmath>

namespace CompassMotion
{
 // Position in cm, heading in radians. Only the small scrolling compass is filtered.
 struct Follow
 {
  double x=0.,y=0.,yaw=0.,stamp=-1.;
  unsigned pawn=0;
  void reset(){stamp=-1.;}
  void sample(double tx,double ty,double angle,double now,unsigned owner)
  {
   const double dt=now-stamp,dx=tx-x,dy=ty-y;
   if(stamp<0. || dt<0. || dt>.25 || owner!=pawn || dx*dx+dy*dy>900.*900.)
   {
    x=tx;y=ty;yaw=angle;
   }
   else if(dt>0.)
   {
    const double amount=1.-std::exp(-20.*dt);
    x+=dx*amount;
    y+=dy*amount;
    // Take the shortest signed turn across the -pi/+pi crossing.
    yaw+=std::remainder(angle-yaw,6.283185307179586)*(1.-std::exp(-24.*dt));
   }
   stamp=now;
   pawn=owner;
  }
 };
}
