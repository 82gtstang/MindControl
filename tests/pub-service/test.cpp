#include "GildedCrownService.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace CrownService;
constexpr Point clear{999.,999.};

static void clearance()
{
 struct Circle { Point center; double radius; };
 std::vector<Circle> furniture={
  {{-400,-245},58},{{-400,-331},32},{{-400,-159},32},{{-314,-245},32},{{-486,-245},32},
  {{298,-245},47},{{298,-163},32},{{298,-327},32},{{100,-80},15},{{100,280},15},
  {{-480,155},51},{{-480,73},32},{{-480,237},32},{{491,280},110},{{-460,-58},20},{{516,449},20}};
 static_assert(StageHeight==182.88 && StairStart==265. && StageSide==465. && Risers==9);
 for(int seat=-SeatPairs;seat<=SeatPairs;++seat)
 {
  const Point c=audienceSeat(seat);
  assert(c.x==StageFront+118. && c.y>StageSide && c.y<1065.);
  if(seat>-SeatPairs) assert((c-audienceSeat(seat-1)).length()==61.);
  furniture.push_back({c,43.}); // 43 + 33 exceeds the performers' 72 cm yield distance
 }
 for(int seat=0;seat<6;++seat)
 {
  const double a=(seat/3.-.5)*std::acos(-1.);
  furniture.push_back({{118.4*std::cos(a),100.+94.4*std::sin(a)},34});
 }
 std::vector<Point> west;
 for(bool east:{false,true}) for(const Route* lane:{
    &route(east,false),&route(east,true),&stageRoute(east,false),&stageRoute(east,true)})
 {
  const auto& line=*lane;
  for(int i=0;i<=1100;++i)
  {
   const Point p=line.at(line.length()*i/1100.).p;
   assert((p-PropBarrel).length()>50.); // 23 cm staves plus the performer's hips
   assert(p.x<415. && p.y>-430. && p.y<1000.); // rail, front wall, stairs and hearth
   if(p.y>StageSide) assert(p.x<StageFront-33. && p.x>-400.);
   if(p.y>=StairStart && p.y<StageSide && p.x<StairCenter+StairWidth*.5+33.)
    assert(std::abs(p.x-stairLane(east))<.01); // enter from the side, between the curtains
   assert(std::abs(p.x)>140. || std::abs(p.y-100.)>93.); // poker table
   for(auto c:furniture) assert((p-c.center).length()>c.radius+33.);
   if(!east) west.push_back(p);
   else for(auto other:west) assert((p-other).length()>76.); // any relative timing
  }
 }
}

// Project the cane sweeps, overhead lift and foot contacts from the
// baked performance into the seated camera at several display shapes.
static void checkView(int seat)
{
 struct Target { double x,y,z; };
 const Target points[]={{-208.,-184.,245.},{-173.,-139.,342.},{-252.,-219.,254.},
                        {-232.,184.,245.},{-197.,139.,342.},{-276.,219.,254.},
                        {NearMark+50.,-100.,StageHeight},{StageCenter+50.,100.,StageHeight}};
 const double row=seat*55.,reach=18.-StageCenter;
 const double distance=std::hypot(reach,row);
 const double pitch=std::atan2(AudienceAim-194.,distance);
 for(const auto& p:points)
 {
  const double x=18.-p.x,y=row-p.y,z=p.z-194.;
  const double along=(x*reach+y*row)/distance;
  const double horizontal=(y*reach-x*row)/distance;
  const double depth=along*std::cos(pitch)+z*std::sin(pitch);
  const double vertical=z*std::cos(pitch)-along*std::sin(pitch);
  for(double aspect:{1.10,4./3.,16./9.,20./9.,2.4})
  {
   const double halfWidth=depth*std::tan(audienceFov(aspect)*std::acos(-1.)/360.);
   assert(std::abs(horizontal)<halfWidth*.97);
   assert(std::abs(vertical)<halfWidth*.97/aspect);
  }
 }
}

static void watchFromEachChair()
{
 for(int seat=-SeatPairs;seat<=SeatPairs;++seat)
 {
  checkView(seat);
  const Point player=audienceSeat(seat);
  Duet duet;
  Trip pair[]={Trip(false),Trip(true)};
  bool witnessed=false;
  for(int frame=0;frame<120*30;++frame)
  {
   for(auto& t:pair)
    t.advance(1./30.,player,3.4,&duet);
   if(pair[0].task==Task::Dance && pair[1].task==Task::Dance)
   {
    witnessed=true;
    break;
   }
  }
  assert(witnessed);
 }
}

static void show(int fps,bool eastFirst)
{
 Duet duet;
 Taproom bar;
 int poured[2]{},picked[2]{},kits[2]{},stowed[2]{};
 Trip pair[]={Trip(false),Trip(true)};
 int delivered[2]{},dances[2]{},start[2]{},returns[2]{};
 for(int frame=0;frame<360*fps;++frame)
 {
  const auto previous=bar;
  bar.advance(1./fps);
  assert(bar.poseTime()>=0. && bar.poseTime()<=Taproom::WalkEnd);
  assert(bar.y>=Taproom::lane(false) && bar.y<=Taproom::lane(true));
  assert(std::abs(bar.y-previous.y)<112./fps);
  const auto draw=bar.sample();
  if(draw.stream>0.)
  {
   assert(draw.lever==1. && draw.fill>0. && draw.fill<1.);
   assert(draw.x==505. && draw.z==97. && draw.offsetY==-20.);
   assert(bar.orders[bar.station]==Order::Filling);
  }
  if(bar.work==Taproom::Work::Drawing)
  {
   assert(bar.y==Taproom::lane(bar.station));
   assert(draw.x>=Taproom::RailX && draw.x<=505. && draw.z>=96. && draw.z<105.);
   if(draw.x<505.) assert(draw.fill==1. && draw.stream==0.);
   if(previous.work==bar.work) assert(draw.fill>=previous.sample().fill);
  }
  for(bool east:{eastFirst,!eastFirst})
  {
   auto& t=pair[east];
   const auto old=t;
   const bool ready=bar.orders[east]==Order::Ready;
   if(ready && previous.orders[east]!=Order::Ready)
   {
    ++poured[east];
    assert(bar.station==east && draw.fill==1. && draw.lever==0.);
    assert(draw.x==Taproom::RailX && draw.z==Taproom::RailZ && draw.offsetY==0.);
   }
   t.advance(1./fps,clear,3.4,&duet,&bar);
   if(t.task==Task::Pickup && old.task!=Task::Pickup)
   {
    assert(ready && bar.orders[east]==Order::Empty);
    assert(++picked[east]==poured[east]);
   }
   if(t.holdingKit!=old.holdingKit)
   {
    assert(t.atBarrel() && t.mugInHand()==0.);
    assert(std::abs(t.propTime-GripTime)<1./fps+.0001);
    if(t.holdingKit) ++kits[east]; else ++stowed[east];
   }
   if(t.atBarrel())
   {
    assert((t.position-propStop(east)).length()<.001 && t.speed==0.);
    assert(std::abs(angle(t.heading-(east?180.:0.)))<.001);
    assert(std::abs((propSlot(east)-t.position).length()-46.)<.001);
   }
   if(t.task==Task::Dance || t.floorLift>0.) assert(t.holdingKit && t.propTime==PropDuration);
   if(!t.onExcursion) assert(!t.holdingKit && t.propTime==0.);
   if(t.holdingKit) assert(kits[east]-stowed[east]==1); else assert(kits[east]==stowed[east]);
   if(t.task==Task::Deliver && old.task!=t.task) ++delivered[east];
   const auto delta=t.position-old.position;
   assert(delta.length()<=120.01/fps);
   if(delta.length()>.01) assert(std::abs(angle(t.heading-delta.yaw()))<6.);
   assert(t.floorLift>=0. && t.floorLift<=StageHeight);
   assert(std::abs(t.floorLift-old.floorLift)<74./fps);
   if(t.onExcursion)
   {
    assert(t.mugInHand()==0. && t.carryWeight==0. && t.servePhase==0.);
    if(!inWing(t.position) || t.position.y<=StairStart-Tread/2.) assert(t.floorLift==0.);
    else if(t.position.y>=StageSide+Tread/2.) assert(t.floorLift==StageHeight);
    else
    {
     const double risers=std::floor((t.position.y-StairStart)/Tread)+1.;
     assert(std::abs(t.floorLift-(StageHeight/Risers)*risers)<=StageHeight/(2.*Risers)+.001);
     assert(std::abs(t.position.x-stairLane(east))<.01);
    }
   }
   if(t.task==Task::Dance)
   {
    if(old.task!=Task::Dance)
    {
     assert(delivered[east]>=(dances[east]?2:1));
     delivered[east]=0;
     ++dances[east];
     start[east]=frame;
    }
    assert(t.position.x==(east?NearMark:StageCenter) && t.position.y==(east?665.:865.));
    assert(t.onExcursion && t.floorLift==StageHeight && t.walkWeight==0.);
    assert(t.danceWeight>=0. && t.danceWeight<=1.);
    assert(t.heading==0.); // turns are already in each performer's baked clip
    assert(t.danceWeight==smooth(2.*std::min(t.danceSeconds,DanceDuration-t.danceSeconds)));
   }
   if(old.task==Task::Dance && t.task!=Task::Dance)
   {
    assert(std::abs(frame-start[east]-16*fps)<=1);
    assert(t.returning && t.task==Task::Align && std::abs(t.heading)<2. && t.danceWeight==0.);
   }
   if(old.onExcursion && !t.onExcursion)
   {
    assert((t.position-route(east,t.poker).at(0.).p).length()<.01);
    ++returns[east];
   }
  }
  if(dances[0]==dances[1]) assert(std::abs(start[0]-start[1])<=1);
  if(pair[0].task==Task::Dance && pair[1].task==Task::Dance)
   assert(std::abs(pair[0].danceSeconds-pair[1].danceSeconds)<1.01/fps);
 }
 assert(returns[0]>=3 && returns[1]>=3);
 for(bool east:{false,true})
 {
  assert(stowed[east]>=3 && picked[east]>=3);
  assert(poured[east]==picked[east] || poured[east]==picked[east]+1);
 }
 std::printf("%d Hz, %d synchronized duets, both returned to service\n",fps,returns[0]);
}

static void blockedStep(bool east)
{
 Duet duet;
 Trip blocked(east),other(!east);
 const Point player{stairLane(east),StairStart+5.*Tread};
 bool servedAgain=false;
 for(int frame=0;frame<115*30;++frame)
 {
  blocked.advance(1./30.,player,3.4,&duet);
  other.advance(1./30.,player,3.4,&duet);
  assert((blocked.position-player).length()>=70.);
  if(other.task==Task::Deliver && other.poker==east) servedAgain=true;
 }
 assert(blocked.onExcursion && blocked.speed==0. && servedAgain);
 const auto paused=blocked;
 for(int i=0;i<60;++i)
 {
  blocked.advance(1./30.,clear,3.4,&duet);
  other.advance(1./30.,clear,3.4,&duet);
 }
 assert(blocked.distance>paused.distance && blocked.floorLift>paused.floorLift);
 // Missing a cue cannot leave independent, out-of-sync loops going.
 for(int i=0;i<230*30;++i)
 {
  blocked.advance(1./30.,clear,3.4,&duet);
  other.advance(1./30.,clear,3.4,&duet);
  if(blocked.task==Task::Dance && other.task==Task::Dance)
  {
   assert(std::abs(blocked.danceSeconds-other.danceSeconds)<.034);
   return;
  }
 }
 assert(false && "duet did not resume after player moved");
}

static void run(bool east,int fps)
{
 // Simulate the same character imported at several different base rotations.
 const Point axes[]={{1,0},{0,1},{0,-1},{-1,0},{.6,-.8}};
 Trip t(east);
 int delivered[2]={0,0};
 double maxError=0.;
 for(int i=0;i<134*fps;++i)
 {
  const auto before=t;
  t.advance(1./fps,clear,3.4);
  const Point delta=t.position-before.position;
  assert(delta.length()<=120.01/fps);
  assert(std::abs(angle(t.heading-before.heading))*fps<162.);
  assert(t.walkWeight>=0. && t.walkWeight<=1.);
  if(delta.length()>.01)
  {
   for(auto forward:axes)
   {
    const Point left{1.,-5.},right{1.,5.};
    const double offset=meshOffset(left,left+forward*7.,right,right+forward*7.);
    const double facing=t.heading+offset+forward.yaw();
    const double error=std::abs(angle(facing-delta.yaw()));
    maxError=std::max(maxError,error);
    assert(error<6.);
   }
  }
  if(before.task==Task::Walking && t.task==Task::Walking)
  {
   const double cycles=std::remainder(t.walkPhase-before.walkPhase,1.);
   assert(std::abs(cycles*147.-std::abs(t.distance-before.distance))<1.e-6);
   assert(t.speed>0.); // no stop at a curve join
  }
  if(t.task==Task::Deliver)
  {
   assert(std::abs(angle(t.heading-t.targetYaw()))<.01 && t.speed==0.);
   if(t.servePhase<.39) assert(t.mugInHand()==1.);
   if(t.servePhase>.56) assert(t.mugInHand()==0.);
   if(before.task!=t.task) ++delivered[t.poker];
  }
  if(t.task==Task::Walking) assert(t.mugInHand()==(t.returning?0.:1.));
  if(t.task==Task::Waiting) assert(!t.returning && t.walkWeight==0.);
 }
 assert(delivered[0]>=2 && delivered[1]>=2);
 std::printf("%s %d Hz, %d deliveries, peak heading error %.2f degrees\n",
  east?"east":"west",fps,delivered[0]+delivered[1],maxError);
}

static void yieldToPlayer(bool east)
{
 Trip t(east);
 const auto player=t.path().at(200.).p;
 for(int i=0;i<15*30;++i)
 {
  t.advance(1./30.,player,3.4);
  assert((player-t.position).length()>=70.);
 }
 assert(t.task==Task::Walking && t.walkWeight==0. && t.speed==0.);
 const auto paused=t;
 t.advance(1.,player,3.4);
 assert(t.walkPhase==paused.walkPhase && t.distance==paused.distance);
 t.advance(1.,clear,3.4);
 assert(t.distance>paused.distance && t.distance-paused.distance<2.);
 for(int i=0;i<30*15 && t.task!=Task::Deliver;++i) t.advance(1./30.,clear,3.4);
 assert(t.task==Task::Deliver);
}

static void holdOrders()
{
 Taproom bar;
 bar.request(true);
 bar.request(false);
 for(int frame=0;frame<1200;++frame)
 {
  bar.request(false);
  bar.advance(1./30.);
  if(frame<120) assert(!bar.collect(false) && !bar.collect(true));
 }
 for(bool east:{false,true})
 {
  assert(bar.orders[east]==Order::Ready);
  assert(bar.collect(east));
  assert(!bar.collect(east));
 }
}

int main()
{
 holdOrders();
 clearance();
 watchFromEachChair();
 for(bool east:{false,true})
 {
  for(int fps:{15,20,30,60,90})
  {
   run(east,fps);
   show(fps,east);
  }
  yieldToPlayer(east);
  blockedStep(east);
 }
}
