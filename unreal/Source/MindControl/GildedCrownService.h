#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include "GildedCrownTaproom.h"

// Pub-local centimetres, degrees. Kept independent of the scene so the exact
// same paths, foot timing and player yielding can be exercised without Unreal.
namespace CrownService
{
 struct Point
 {
  double x, y;
  Point operator+(Point p) const { return {x+p.x,y+p.y}; }
  Point operator-(Point p) const { return {x-p.x,y-p.y}; }
  Point operator*(double scale) const { return {x*scale,y*scale}; }
  double length() const { return std::sqrt(x*x+y*y); }
  double yaw() const { return std::atan2(y,x)*57.29577951308232; }
 };
 inline double angle(double degrees) { return std::remainder(degrees,360.); }
 inline double smooth(double t)
 {
  t=std::clamp(t,0.,1.);
  return t*t*(3.-2.*t);
 }
 // The imported rest pose may face any horizontal axis. Measure once, after
 // Interchange has applied the glTF root and converted into Unreal coordinates.
 inline double meshOffset(Point footL,Point toeL,Point footR,Point toeR)
 {
  return -((toeL-footL)+(toeR-footR)).yaw();
 }

 struct Sample { Point p; double yaw, distance; };
 class Route
 {
  static constexpr int Resolution=48;
  std::array<Sample,8*Resolution+1> points{};
  int count=1;
 public:
  double barrelStop=0.;
  explicit Route(Point start) { points[0].p=start; }
  // Cubic controls at adjoining segments share a tangent. Bake arc lengths
  // once, so unequal segments don't change the walking cadence at a corner.
  void bend(Point b,Point c,Point d)
  {
   const Point a=points[count-1].p;
   if(count==1) points[0].yaw=(b-a).yaw();
   for(int i=1;i<=Resolution;++i)
   {
    const double t=double(i)/Resolution,u=1.-t;
    const Point p=a*(u*u*u)+b*(3.*u*u*t)+c*(3.*u*t*t)+d*(t*t*t);
    const Point tangent=(b-a)*(u*u)+(c-b)*(2.*u*t)+(d-c)*(t*t);
    const auto& last=points[count-1];
    points[count++]={p,tangent.yaw(),last.distance+(p-last.p).length()};
   }
  }
  double length() const { return points[count-1].distance; }
  Sample at(double s) const
  {
   if(s<=0.) return points[0];
   if(s>=length()) return points[count-1];
   const auto it=std::lower_bound(points.begin()+1,points.begin()+count,s,
    [](const Sample& p,double distance){return p.distance<distance;});
   const auto& a=*(it-1);
   const double t=(s-a.distance)/(it->distance-a.distance);
   return {a.p+(it->p-a.p)*t,a.yaw+angle(it->yaw-a.yaw)*t,s};
  }
 };

 inline void westAisle(Route& line)
 {
  line.bend({410,-385},{377,-409},{316,-409});
  line.bend({180,-409},{90,-321},{-92,-282});
 }

 inline const Route& route(bool east,bool poker)
 {
  static const auto paths=[]{
   // Two pickup spots along the rail. West goes around the *south* dining
   // chair, east stays above it. Neither enters the stair or bartender lanes.
   std::array<Route,4> r{Route({410,-318}),Route({410,-318}),
                         Route({409,-118}),Route({409,-118})};
   westAisle(r[0]);
   westAisle(r[1]);
   r[0].bend({-183,-262.5},{-184,-126},{-255,-126});
   r[0].bend({-291,-126},{-302,-147},{-326,-171}); // dice, between two seated patrons
   r[1].bend({-183,-262.5},{-240,-156},{-240,-32});
   r[1].bend({-240,38},{-215,100},{-157,100});     // poker, west
   r[2].bend({409,-170},{406,-224},{379,-245});    // dining, east
   r[3].bend({409,-36},{272,100},{157,100});       // poker, east
   return r;
  }();
  return paths[(east?2:0)+(poker?1:0)];
 }

 // Same pub-local centimetres as the Velvet theatre in build_gilded_crown_props.
 inline constexpr double StageHeight=182.88, StageFront=-190., StageCenter=-326., NearMark=-302.;
 inline constexpr int Risers=9;
 inline constexpr double Tread=25., StageSide=465., StairCenter=-310., StairWidth=180.;
 inline constexpr double StairStart=StageSide-(Risers-1)*Tread;
 inline constexpr Point PropBarrel={-310.,217.};
 inline constexpr Point propSlot(bool east) { return {PropBarrel.x+(east?9.:-9.),PropBarrel.y}; }
 inline constexpr Point propStop(bool east) { return {PropBarrel.x+(east?55.:-55.),PropBarrel.y}; }
 inline constexpr double GripTime=.60, PropDuration=2.;
 inline constexpr int SeatPairs=4;
 inline constexpr Point audienceSeat(int index) { return {-72.,765.+61.*index}; }
 // Horizontal and vertical coverage measured against the extended cane
 // and grounded boots from every chair, including on a folded phone.
 inline constexpr double AudienceAim=StageHeight+116.;
 inline double audienceFov(double aspect)
 {
  return std::atan(std::max(.87,.485*aspect))*360./std::acos(-1.);
 }
 inline constexpr double stairLane(bool east) { return StairCenter+(east?1.:-1.)*StairWidth/4.; }

 // Both women enter and leave through the side wing nearest the card tables.
 // The rear lane curves around the near mark even when its performer is waiting.
 inline const Route& stageRoute(bool east,bool toCounter)
 {
  static const auto paths=[]{
   std::array<Route,4> r{Route({-326,-171}),Route({157,100}),
                         Route({410,-318}),Route({409,-118})};
   r[0].bend({-245,-90},{-258,-26},{-294,32});
   r[1].bend({224,100},{226,210},{226,260});
   // Reverse these two approaches to return to the bar after the duet.
   westAisle(r[2]);
   r[2].bend({-183,-262.5},{-258,-26},{-294,32});
   r[3].bend({409,95},{226,90},{226,260});
   constexpr double rear=stairLane(false),front=stairLane(true);
   for(int i:{0,2})
   {
    r[i].bend({-334,98},{propStop(false).x,156},propStop(false));
    r[i].barrelStop=r[i].length();
    r[i].bend({propStop(false).x,229},{rear,241},{rear,StairStart-Tread*.5});
    r[i].bend({rear,358},{rear,452},{rear,558});
    r[i].bend({rear,605},{-388,625},{-388,665});
    r[i].bend({-388,716},{StageCenter,795},{StageCenter,865});
    // Round the poker seats, then head into the front lane below the first tread.
    r[i+1].bend({226,370},{67,349},{-44,349});
    r[i+1].bend({-136,349},{-142,178},{-205,178});
    r[i+1].bend({-237,178},{propStop(true).x,190},propStop(true));
    r[i+1].barrelStop=r[i+1].length();
    r[i+1].bend({propStop(true).x,229},{front,241},{front,StairStart-Tread*.5});
    r[i+1].bend({front,350},{front,475},{front,560});
    r[i+1].bend({front,610},{-287,638},{NearMark,665});
   }
   return r;
  }();
  return paths[(east?1:0)+(toCounter?2:0)];
 }

 // The east approach also passes the front of the stairs at floor level.
 // Only change elevation while inside the side access corridor.
 inline bool inWing(Point p) { return std::abs(p.x-StairCenter)<StairWidth*.5; }
 inline constexpr double DanceDuration=16.;
 // The duet includes its turns, steps and weight shifts on the skeleton.
 // Both actors stay facing the audience at their marks until the exit pivot.
 inline constexpr double danceYaw(double, bool) { return 0.; }

 // Both actor timers run on the game thread. A cue is consumed once on
 // each side. Someone held up by a player cannot strand her partner.
 struct Duet
 {
  bool ready[2]{},cue[2]{},inviteEast=false;
  bool join(bool east,double wait)
  {
   ready[east]=true;
   if(ready[!east]) cue[0]=cue[1]=true;
   if(!cue[east] && wait<DanceDuration) return false;
   ready[east]=cue[east]=false;
   return true;
  }
 };

 enum class Task { Waiting, Pickup, Align, Walking, FaceTable, Deliver, FaceBarrel, Props, FaceStage, Cue, Dance };
 struct Trip
 {
  // At 170 cm, each ankle travels 52.5 cm in 10/28 of Walk_Fast_Loop.
  static constexpr double Stride=147.;
  static constexpr double Brake=245.;
  static constexpr double ReachYaw=-25.; // allow for the right arm's lateral offset
  bool east, poker, returning=false;
  Task task=Task::Waiting;
  Point position;
  double heading=ReachYaw, distance=0., speed=0., walkPhase=.375, walkWeight=0.;
  double elapsed=0., duration, startYaw=0., turn=0., servePhase=0., carryWeight=0.;
  bool onExcursion=false,perform=true,holdingKit=false;
  double propTime=0.;
  bool atBarrel() const { return task==Task::Props; }
  double danceSeconds=0.,danceWeight=0.,floorLift=0.;
  explicit Trip(bool isEast):east(isEast),poker(isEast),
   position(route(east,poker).at(0.).p),duration(isEast?2.1:.4) {}
  const Route& path() const { return onExcursion?stageRoute(east,returning):route(east,poker); }
  double targetYaw() const { return (poker?(east?180.:0.):(east?180.:-135.))+ReachYaw; }
  void begin(Task next,double seconds)
  {
   task=next;
   elapsed=0.;
   duration=seconds;
  }
  void pivot(Task next,double yaw)
  {
   startYaw=heading;
   turn=angle(yaw-heading);
   begin(next,.18+std::abs(turn)/120.);
  }
  // At the counter, blend the tankard from the rail into the hand. At the
  // table it leaves the fingers during extension, before the arms draw back.
  double mugInHand() const
  {
   if(onExcursion) return 0.;
   if(task==Task::Pickup) return smooth((servePhase-.47)/.14);
   if(task==Task::Deliver) return 1.-smooth((servePhase-.40)/.15);
   return returning||task==Task::Waiting ? 0. : 1.;
  }

  void step(double dt,Point player,double serveSeconds,Duet* duet,Taproom* bar)
  {
   elapsed+=dt;
   const auto& line=path();
   if(task==Task::Cue)
   {
    if(!duet || duet->join(east,elapsed)) begin(Task::Dance,DanceDuration);
    return;
   }
   if(task==Task::Dance)
   {
    danceSeconds=std::min(elapsed,duration);
    danceWeight=smooth(2.*std::min(danceSeconds,duration-danceSeconds));
    heading=danceYaw(danceSeconds,east);
    if(elapsed>=duration)
    {
     returning=true;
     distance=path().length();
     // Pivot from the audience toward the side exit before stepping away.
     pivot(Task::Align,path().at(distance).yaw+180.);
    }
    return;
   }
   if(task==Task::Props)
   {
    // Reverse the same motion on the return. Neither the hand nor the
    // barrel displays a second copy while the other owns the prop.
    propTime=std::clamp(returning?duration-elapsed:elapsed,0.,duration);
    holdingKit=propTime>=GripTime;
    if(elapsed>=duration) pivot(Task::Align,line.at(distance).yaw+(returning?180.:0.));
    return;
   }
   if(task==Task::Waiting)
   {
    if(bar) bar->request(east);
    if(elapsed>=duration && (!bar || bar->collect(east))) begin(Task::Pickup,serveSeconds);
    return;
   }
   if(task==Task::Pickup || task==Task::Deliver)
   {
    const bool pickup=task==Task::Pickup;
    servePhase=std::clamp(elapsed/duration,0.,1.);
    carryWeight=pickup?smooth((servePhase-.73)/.16):1.-smooth(servePhase/.21);
    if(elapsed<duration) return;
    servePhase=0.;
    if(!pickup && duet && perform && poker==east)
    {
     if(!east) duet->inviteEast=false;
     onExcursion=true;
     distance=0.;
     danceSeconds=0.;
     pivot(Task::Align,path().at(0.).yaw);
     return;
    }
    returning=!pickup;
    pivot(Task::Align,returning?line.at(line.length()).yaw+180.:line.at(0.).yaw);
    return;
   }
   if(task==Task::Align || task==Task::FaceTable || task==Task::FaceBarrel || task==Task::FaceStage)
   {
    const double t=std::clamp(elapsed/duration,0.,1.);
    const double delta=turn*smooth(t);
    heading=angle(startYaw+delta);
    // Small foot adjustments through a pivot. Don't play full forward steps
    // while stationary or translate sideways as the torso catches up.
    walkWeight=.28*4.*t*(1.-t)*std::min(1.,std::abs(turn)/60.);
    walkPhase=std::fmod(.375+std::abs(delta)/160.,1.);
    if(t<1.) return;
    if(task==Task::Align) begin(Task::Walking,0.);
    else if(task==Task::FaceBarrel) begin(Task::Props,PropDuration);
    else if(task==Task::FaceStage) begin(Task::Cue,0.);
    else if(!returning) begin(Task::Deliver,serveSeconds);
    else
    {
     // The east lane is much shorter. Keep serving until the other
     // performer is nearly back at the bar, then do a final poker run.
     if(east && duet)
     {
      perform=!onExcursion && duet->inviteEast;
      if(perform) duet->inviteEast=false;
     }
     poker=(east && perform && duet) || !poker;
     onExcursion=false;
     danceSeconds=0.;
     returning=false;
     begin(Task::Waiting,east?3.5:1.6);
    }
    return;
   }

   const double sign=returning?-1.:1.;
   const bool stopForProps=onExcursion && holdingKit==returning;
   const double goal=stopForProps?line.barrelStop:(returning?0.:line.length());
   const double remaining=std::abs(distance-goal);
   const double stair=onExcursion && inWing(position)?smooth((position.y-StairStart+60.)/45.)*smooth((StageSide+60.-position.y)/45.):0.;
   const double cruise=(returning?120.:(east?103.:111.))*(1.-stair)+53.*stair;
   const auto ahead=line.at(distance+sign*std::min(remaining,32.));
   const double bend=std::abs(angle(ahead.yaw-line.at(distance).yaw));
   const double stopping=std::sqrt(2.*Brake*remaining);
   double desired=std::min(cruise,std::max(Brake*dt,stopping-Brake*dt));
   desired=std::min(desired,cruise/(1.+.012*bend));
   const double gap=(player-position).length();
   if(gap<130. && (player-ahead.p).length()<gap)
    desired=std::min(desired,std::sqrt(2.*Brake*std::max(0.,gap-72.)));
   speed+=std::clamp(desired-speed,-Brake*dt,195.*dt);
   const double travel=std::min(remaining,speed*dt);
   const auto next=line.at(distance+sign*travel);
   const double nextGap=(player-next.p).length();
   if(nextGap<70. && nextGap<gap) speed=0.;
   else
   {
    position=next.p;
    // Call the next round as the server enters the counter aisle. The
    // bartender can start the pour while she finishes the approach.
    if(bar && returning && next.distance<240.) bar->request(east);
    // A player can delay either route indefinitely. Invite the partner
    // afresh on each return so the next duet falls back into sync.
    if(duet && !east && returning && poker && distance>600. && next.distance<=600.)
     duet->inviteEast=true;
    distance=next.distance;
    heading=angle(next.yaw+(returning?180.:0.));
    // One footfall per tread. Ease through each nosing in either direction.
    if(onExcursion && inWing(position))
    {
     const double steps=(position.y-StairStart)/Tread+.5;
     const double whole=std::floor(steps);
     floorLift=StageHeight*std::clamp((whole+smooth(steps-whole))/Risers,0.,1.);
    }
    walkPhase=std::fmod(walkPhase+travel/(Stride+(2.*Tread-Stride)*stair),1.);
   }
   const double gait=smooth(speed/58.)*(1.+(2.*Tread/Stride-1.)*stair);
   walkWeight+=std::clamp(gait-walkWeight,-6.*dt,6.*dt);
   if(std::abs(distance-goal)<1.e-6)
   {
    speed=0.;
    walkWeight=0.;
    if(stopForProps)
    {
     pivot(Task::FaceBarrel,east?180.:0.);
     return;
    }
    if(onExcursion && !returning)
    {
     pivot(Task::FaceStage,0.);
     return;
    }
    pivot(Task::FaceTable,returning?ReachYaw:targetYaw());
   }
  }

  void advance(double seconds,Point player,double serveSeconds,Duet* duet=nullptr,Taproom* bar=nullptr)
  {
   // Substep low frame rates and avoid a teleport after a long hitch.
   double left=std::clamp(seconds,0.,.12);
   while(left>1.e-8)
   {
    const double dt=std::min(left,1./90.);
    step(dt,player,std::max(serveSeconds,.5),duet,bar);
    left-=dt;
   }
  }
 };
}
