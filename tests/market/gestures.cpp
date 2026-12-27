#include "MarketGestures.h"
#include <cassert>
#include <array>
#include <iostream>

using MarketGestures::Pose;
using MarketGestures::sample;
static std::array<double,20> channels(const Pose& p)
{
 return {p.left.reach,p.left.spread,p.left.rise,p.left.pitch,p.left.inward,p.left.roll,
         p.right.reach,p.right.spread,p.right.rise,p.right.pitch,p.right.inward,p.right.roll,
         p.lean,p.turn,p.tilt,p.gaze,p.yaw,p.nod,p.balance,p.settle};
}
static std::array<double,8> channels(const MarketGestures::Stride& w)
{
 return {w.twist,w.tilt,w.lean,w.chin,w.yaw,w.swing,w.elbow,w.wrist};
}
int main()
{
 int closures=0;
 double last=0.;
 for(int sampleIndex=0;sampleIndex<1884;++sampleIndex)
 {
  const double t=sampleIndex/120.;
  const double lid=MarketGestures::blink(t);
  assert(lid>=0. && lid<=1.000001);
  assert(std::abs(lid-MarketGestures::blink(t+15.7))<.00001);
  if(lid>.98 && last<=.98) ++closures;
  last=lid;
 }
 assert(closures==4);
 for(int role=0;role<MarketGestures::Count;++role)
 {
  const double cycle=MarketGestures::period(role);
  // At rest, empty hands belong beside the hips. The baker supports a
  // loaf and the apothecary always has a vial in the right hand.
  const auto rest=sample(role,0.);
  if(role!=5)
  {
   assert(rest.left.rise<-35. && rest.left.reach<18.);
   if(role!=1) assert(rest.right.rise<-40. && rest.right.reach<13.);
  }
  auto previous=channels(sample(role,-1./120.));
  double peak=-100.,low=100.,leftPeak=-100.,yawMin=1.,yawMax=-1.,hipMin=1.,hipMax=-1.;
  auto walking=channels(MarketGestures::walk(role,0.,0.,0.));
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
   assert(p.settle>0. && p.settle<.02 && std::abs(p.balance)<=1.);
   // A 1.15 Hz walk at 120 Hz crosses several phase wraps and gaze events.
   const double time=frame/120.;
   const double step=time*1.15-std::floor(time*1.15);
   const double look=.4*std::sin(time*2.);
   const auto stride=channels(MarketGestures::walk(role,time,step,look));
   const auto repeat=channels(MarketGestures::walk(role,time,step+1.,look));
   for(std::size_t i=0;i<stride.size();++i)
   {
    assert(std::isfinite(stride[i]) && std::abs(stride[i]-repeat[i])<1.e-8);
    assert(std::abs(stride[i]-walking[i])<.025);
   }
   walking=stride;
   yawMin=std::min(yawMin,p.yaw);
   yawMax=std::max(yawMax,p.yaw);
   hipMin=std::min(hipMin,p.balance);
   hipMax=std::max(hipMax,p.balance);
   leftPeak=std::max(leftPeak,p.left.rise);
   for(auto hand:{p.left,p.right})
   {
    const double length=std::hypot(hand.reach,hand.spread,hand.rise);
    assert(length>18. && length<48.2);
    // The forearm must not flip above the shoulder even at the peak of
    // the greeting. Forward distance is independent of wrist roll.
    assert(hand.rise<1. && hand.reach>0.);
    if(hand.rise<-40.) assert(hand.pitch<.72);
    if((role==1 && hand.rise>-5.) || role==5)
     assert(std::sin(hand.pitch)*std::cos(hand.inward)>.84);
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
  assert(hipMax-hipMin>.5);
  if(role==MarketGestures::Sentry || role==MarketGestures::Scout)
  {
   assert(yawMax-yawMin>.72);
   if(role==MarketGestures::Sentry) assert(peak>0. && low<-40.);
   else assert(leftPeak>-10. && peak<-20.);
  }
  if(role==MarketGestures::Porter) assert(peak>-12. && low<-40.);
  std::cout<<"Validated gesture "<<role<<" over "<<cycle<<" seconds\n";
 }
}
