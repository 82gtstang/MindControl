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
  double balance=0.,settle=0.;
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
 // Short closures between longer, uneven intervals. An actor's gesture clock
 // has its own offset and tempo, so neighbours do not all blink together.
 inline double blink(double seconds)
 {
  const double t=seconds-15.7*std::floor(seconds/15.7);
  double closed=0.;
  for(double start:{1.27,5.18,8.63,13.91})
   closed=std::max(closed,action(t-start,0.,.075,.111,.216));
  return closed;
 }
 inline constexpr int Sentry=6,Scout=7,Porter=8;
 inline constexpr int Count=Porter+1;
 inline double period(int role)
 {
  constexpr double cycles[]={13.9,9.4,8.7,10.3,11.6,8.9,13.6,12.8,12.2};
  static_assert(sizeof(cycles)/sizeof(*cycles)==Count);
  return cycles[std::clamp(role,0,Count-1)];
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
   case Sentry: // Check the lane, recognize a passerby and return the greeting.
   {
    const double scan=cue(.18,.97,1.97,2.82)-cue(7.52,8.2,9.77,10.76);
    const double follow=cue(.46,1.46,1.88,3.1)-cue(7.88,8.64,9.9,10.98);
    const double greet=cue(2.96,4.14,4.94,6.23);
    const double tip=cue(3.1,3.54,3.65,4.23);
    const double rest=cue(6.63,7.69,11.16,12.62);
    p.yaw+=.47*scan-.09*greet;
    p.turn+=.21*follow-.12*greet;
    p.gaze+=.049*follow-.067*greet;
    p.nod+=.108*tip;
    p.lean+=.048*tip-.015*rest;
    p.right={10.+19.*greet+7.*rest,13.-9.*greet-7.*rest,
             -43.5+44.*greet+10.*rest,.24+2.41*greet+.32*rest,.22-.25*greet,.14-.4*greet};
    p.left={9.+2.*tip,14.,-43.1+.72*inhale,.19,.24,.01};
    p.balance=.79*follow+.52*greet-.57*rest;
    break;
   }
   case Scout: // Alert on the other side, thumb hooks under the baldric.
   {
    const double scan=cue(.15,1.04,2.04,2.83)-cue(5.12,6.02,7.14,8.62);
    const double inspect=cue(2.06,2.75,3.69,4.19);
    const double adjust=cue(1.98,3.07,3.75,5.33);
    const double tug=cue(3.09,3.42,3.55,4.17);
    const double reply=cue(9.18,9.92,10.86,11.61);
    p.left={10.+10.*adjust-2.*tug,13.-16.*adjust,-43.7+34.*adjust-3.*tug,
            .22+1.86*adjust,.2+.37*adjust,.38*adjust};
    p.right={11.+9.*reply,14.-2.*reply,-42.9+15.*reply,.32+1.17*reply,.18,.51*reply};
    p.turn-=.192*(cue(.51,1.42,1.96,3.2)-cue(5.52,6.36,7.32,8.94));
    p.yaw+=-.46*scan-.13*inspect+.14*reply;
    p.tilt+=.057*tug;
    p.gaze+=.296*inspect-.083*reply;
    p.lean+=.062*inspect+.032*tug;
    p.balance=-.61*scan+.32*adjust;
    break;
   }
   case Porter: // Shift the weight of a pack and turn to a familiar voice.
   {
    const double move=cue(.58,1.74,3.15,4.24),tug=cue(1.81,2.29,2.38,3.18);
    const double look=cue(2.89,3.59,5.25,6.33)-cue(8.03,8.59,9.59,10.84);
    const double answer=cue(4.32,4.63,4.76,5.25);
    const double open=cue(3.94,4.71,4.95,5.79);
    p.right={10.+10.*move-1.6*tug,12.-15.*move,-43.9+32.*move+3.*tug,.28+1.71*move,.23+.3*move,.21*move};
    p.left={8.+8.*open,13.+3.*tug,-43.9+12.*open,.24+.46*open,.22,.18};
    p.lean+=.05+.113*tug;
    p.turn+=.137*cue(3.18,4.02,5.38,6.79)-.094*move;
    p.tilt+=.064*tug;
    p.gaze+=.225*cue(.23,.79,1.62,2.53);
    p.yaw+=.44*look;
    p.nod+=.14*answer;
    p.balance=.4*move-.59*look;
    p.settle=.007*tug;
    break;
   }
   default:
    p.turn+=.082*glance;
    p.yaw+=.22*glance;
    p.gaze+=.15*cue(9.,9.76,10.5,11.73);
    break;
  }
  // Weight crosses the pelvis before the shoulders settle. A little wrist
  // lag carries the action past the end of its main arc without moving a prop.
  p.balance=std::clamp(p.balance+.38*weight+.13*inhale,-1.,1.);
  p.tilt-=.024*p.balance;
  p.settle+=.0026+.0024*p.balance*p.balance-.0016*breathe;
  p.gaze-=.48*p.lean;
  p.yaw-=.34*p.turn;
  if(role!=1 && role!=5)
  {
   const double free=std::sin(beat*3.-.34),carry=std::sin(beat*2.+.57);
   p.left.pitch+=.037*free;
   p.right.pitch-=.031*carry;
   p.left.rise+=.28*free;
   p.right.rise+=.28*carry;
  }
  return p;
 }

 struct Stride
 {
  double twist,tilt,lean,chin,yaw,swing,elbow,wrist;
 };
 inline Stride walk(int role,double seconds,double phase,double look)
 {
  // Arm swing and torso twist follow foot contacts. Looking and breathing
  // run on a separate, slower clock so the head never bobs on every step.
  const double step=6.283185307179586*phase;
  const double t=seconds-std::floor(seconds/11.9)*11.9;
  const double scan=action(t,.45,1.42,2.6,3.54)-action(t,6.34,6.98,8.12,9.45);
  const double down=action(t,3.89,4.77,5.25,6.11);
  const double breath=std::sin(seconds*1.58)+.24*std::sin(seconds*2.01);
  const bool watching=role==Sentry || role==Scout;
  const double bias=role==Scout?-1.:1.;
  const double aim=std::clamp(look+bias*(watching?.38:.21)*scan,-.65,.65);
  const double sweep=std::cos(step-.16);
  const double twist=-.035*sweep+.19*aim;
  const double swing=(watching?.079:role==Porter?.044:-.016)*sweep;
  const double arm=watching?-.105:role==Porter?-.131:-.044;
  return {twist,.016*std::sin(step+.22),.007*breath+(role==Porter?.064:watching?-.016:.009),
          .008*breath+down*(watching?.052:.142)-.012*std::cos(2.*step-.2),
          aim-.87*twist,swing,arm+.031*std::cos(step-.65),.061*std::sin(step-.64)};
 }
}
