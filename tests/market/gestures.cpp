#include "MarketGestures.h"
#include <cassert>
#include <array>
#include <iostream>

using MarketGestures::Pose;
using MarketGestures::sample;
static std::array<double,18> channels(const Pose& p)
{
 return {p.left.reach,p.left.spread,p.left.rise,p.left.pitch,p.left.inward,p.left.roll,
         p.right.reach,p.right.spread,p.right.rise,p.right.pitch,p.right.inward,p.right.roll,
         p.lean,p.turn,p.tilt,p.gaze,p.yaw,p.nod};
}
int main()
{
 for(int role=0;role<6;++role)
 {
  const double cycle=MarketGestures::period(role);
  auto previous=channels(sample(role,-1./120.));
  double peak=-100.,low=100.;
  for(int frame=0;frame<=int(cycle*120.)+1;++frame)
  {
   const auto p=sample(role,frame/120.);
   const auto now=channels(p),next=channels(sample(role,cycle+frame/120.));
   for(std::size_t i=0;i<now.size();++i)
   {
    assert(std::isfinite(now[i]) && std::abs(now[i]-next[i])<1.e-6);
    const bool translation=(i<3 || (i>=6 && i<9));
    assert(std::abs(now[i]-previous[i])<(translation?1.:.06));
   }
   for(auto hand:{p.left,p.right})
   {
    const double length=std::hypot(hand.reach,hand.spread,hand.rise);
    assert(length>18. && length<48.2);
   }
   if(role==5)
   {
    assert(p.left.rise==p.right.rise && p.left.reach==p.right.reach);
    assert(p.left.rise>=-24.);
   }
   peak=std::max(peak,p.right.rise);
   low=std::min(low,p.right.rise);
   previous=now;
  }
  if(role==1) assert(peak>-1. && low>=-19. && low<-17.);
  std::cout<<"Validated gesture "<<role<<" over "<<cycle<<" seconds\n";
 }
}
