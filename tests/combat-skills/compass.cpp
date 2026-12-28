#include "CompassMotion.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
 for(int fps:{15,24,30,60,90,120})
 {
  CompassMotion::Follow view;
  const double pi=std::acos(-1.);
  view.sample(0.,0.,pi-.1,0.,1);
  for(int i=1;i<=fps;++i)
  {
   const double t=double(i)/fps;
   const auto before=view;
   view.sample(600.*t,-300.*t,-pi+.1,t,1);
   assert(before.x<=view.x && view.x<=600.*t && view.y<=before.y && view.y>=-300.*t);
   assert(view.yaw>=before.yaw && view.yaw<=pi+.1+1e-10);
   assert(std::abs(view.yaw-(pi+.1-.2*std::exp(-24.*t)))<1e-9);
   const auto once=view;
   view.sample(600.*t,-300.*t,-pi+.1,t,1);
   assert(view.x==once.x && view.y==once.y && view.yaw==once.yaw);
  }
  assert(view.x>570. && view.y<-285.);
  const double end=view.x;
  for(int i=1;i<=fps;++i)
  {
   const double t=double(i)/fps;
   view.sample(600.,-300.,-pi+.1,1.+t,1);
   assert(std::abs(view.x-(600.-(600.-end)*std::exp(-20.*t)))<1e-8);
   assert(view.x<=600. && view.y>=-300.);
  }
  view.sample(-3000.,20.,1.,2.01,1);
  assert(view.x==-3000. && view.y==20. && view.yaw==1.);
  view.sample(-2900.,30.,2.,2.02,2);
  assert(view.x==-2900. && view.yaw==2.);
  view.sample(-2800.,40.,0.,3.,2);
  assert(view.x==-2800.);
  view.reset();
  view.sample(-2700.,50.,0.,3.01,2);
  assert(view.x==-2700.);
 }
 std::cout<<"Compass tracking, heading wrap, repeat draws, stops and teleports passed at six frame rates.\n";
}
