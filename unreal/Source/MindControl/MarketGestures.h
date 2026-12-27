#pragma once
#include <algorithm>
#include <cmath>

namespace MarketGestures
{
 // Coordinates are cm for a 170 cm vendor in the direction of travel, scaled
 // to each skeleton by the solver. Hand offsets are measured from the shoulder.
 struct Hand
 {
  double reach,spread,rise,pitch,inward,roll;
 };
 struct Pose
 {
  Hand left,right;
  double lean,turn,tilt,gaze,yaw,nod;
 };
 inline double ease(double t)
 {
  const double x=std::clamp(t,0.,1.);
  return x*x*x*(10.+x*(-15.+6.*x));
 }
 // The held portion has zero speed and acceleration at each edge. Phase
 // overlaps give gaze, shoulders and wrist separate starts and follow-through.
 inline double action(double time,double a,double b,double c,double d)
 {
  return ease((time-a)/(b-a))*ease((d-time)/(d-c));
 }
 inline double period(int role)
 {
  constexpr double cycles[]={13.9,9.4,8.7,10.3,11.6,8.9};
  return cycles[std::clamp(role,0,5)];
 }
 inline Pose sample(int role,double seconds)
 {
  const double cycle=period(role);
  const double u=seconds/cycle;
  const double t=(u-std::floor(u))*cycle;
  const double beat=t*6.283185307179586/cycle;
  const double inhale=std::sin(beat*3.+.73),weight=std::sin(beat-.6);
  const double breathe=.65*inhale+.35*std::sin(beat*2.);
  const double glance=action(t,.22,.83,1.7,2.32)-action(t,5.5,6.25,7.15,8.1);
  const auto cue=[t](double a,double b,double c,double d){return action(t,a,b,c,d);};
  const double nod=cue(3.1,3.39,3.44,3.86)+.63*cue(3.69,3.92,3.98,4.28);
  Pose p{{8.-weight,12.,-44.2,.22,.22,.0},{9.+weight,12.5,-43.9,.25,.20,.0},
         .023+.018*breathe,.024*weight,-.025*weight,.015*breathe,.055*glance,.028*nod};
  switch(role)
  {
   case 1: // Apothecary turns to her stock, lifts a vial and introduces it with the free hand.
   {
    const double lift=cue(.62,1.98,5.6,6.9);
    const double offer=cue(2.19,3.13,4.81,5.74);
    const double palm=cue(1.19,2.52,4.64,6.43);
    const double look=cue(.06,.5,1.26,1.92)+cue(5.66,6.26,7.31,8.06);
    p.right={24.+lift*5.+9.8*offer,-.5-4.*offer,-17.8+17.3*lift-2.*offer+.62*breathe,
             1.89+.05*breathe,.24+.065*lift,.035};
    p.left={17.+palm*17.,8.-palm*16.,-36.+palm*25.+.5*breathe,
            .66+1.15*palm,.25+.30*palm,.92*palm};
    p.lean+=.095*offer+.058*look;
    p.turn-=.088*offer;
    p.yaw+=.26*look-.09*lift;
    p.gaze+=.27*look-.09*offer;
    p.nod+=.087*nod;
    break;
   }
   case 2: // Conversation, listen, nod and counterpoint with the second hand.
   {
    const double say=cue(.18,.98,2.4,3.41),reply=cue(4.58,5.42,6.08,7.11);
    const double accent=cue(1.18,1.5,1.58,2.06);
    p.left={10.+say*21.,11.-say*9.,-43.+25.*say+6.*accent,.26+say*1.68,.34,.86*say};
    p.right={9.+reply*22.,12.+reply*1.,-44.+reply*27.,.28+1.52*reply,.3,.56*reply};
    p.turn+=.115*(say-reply);
    p.gaze+=.07*say;
    p.nod+=.13*nod;
    p.yaw+=.13*reply-.07*say;
    p.lean+=.065*reply;
    break;
   }
   case 3: // Shopper examines a bottle, draws back and checks with its owner.
   {
    const double inspect=cue(.72,1.96,4.4,5.61),reach=cue(1.5,2.6,3.7,4.96);
    const double look=cue(0.,.72,4.59,5.69);
    p.right={9.+reach*24.,11.-reach*14.,-43.+reach*29.,.28+reach*1.34,.27,.14*reach};
    p.yaw+=.13*look-.29*cue(5.72,6.25,7.6,8.12);
    p.lean+=.19*inspect;
    p.gaze+=.31*look;
    p.turn-=.075*reach;
    break;
   }
   case 4: // Catch a passerby's eye, beckon twice, open a palm towards the stall.
   {
    const double hello=cue(.8,2.18,4.92,6.23);
    const double gesture=cue(2.2,2.58,2.82,3.26)+cue(3.33,3.71,3.94,4.48);
    const double invite=cue(4.69,5.77,7.64,8.92);
    p.right={9.+hello*22.-5.*gesture,12.-hello*4.,-43.8+hello*40.+gesture*2.,
             .32+hello*1.85+.35*gesture,.25,.3*hello};
    p.left={9.+invite*21.,12.+invite*6.,-43.8+invite*31.,.3+1.48*invite,.23,.77*invite};
    p.yaw+=.26*cue(.16,.88,3.97,5.55)-.17*invite;
    p.turn+=.13*(hello-invite);
    p.nod+=.07*invite;
    break;
   }
   case 5: // A baker presents one loaf, with both palms supporting the same weight.
   {
    const double show=cue(1.07,2.73,4.83,6.68);
    const double look=cue(.14,.65,1.56,2.26)+cue(5.32,6.06,7.23,7.79);
    p.right=p.left={24.+show*13.,-5.,-23.+show*11.+.48*breathe,1.71,.16,.98};
    p.lean+=.122*show;
    p.turn*=.36;
    p.gaze+=.22*look-.13*show;
    p.nod+=.075*nod;
    break;
   }
   default:
    p.turn+=.082*glance;
    p.yaw+=.22*glance;
    p.gaze+=.15*cue(9.,9.76,10.5,11.73);
    break;
  }
  return p;
 }
}
