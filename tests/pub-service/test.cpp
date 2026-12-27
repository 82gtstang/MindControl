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
  {{298,-245},47},{{298,-163},32},{{298,-327},32},{{100,-80},15},{{100,280},15}};
 for(int seat=0;seat<6;++seat)
 {
  const double a=(seat/3.-.5)*std::acos(-1.);
  furniture.push_back({{118.4*std::cos(a),100.+94.4*std::sin(a)},34});
 }
 std::vector<Point> west;
 for(bool east:{false,true}) for(bool poker:{false,true})
 {
  const auto& line=route(east,poker);
  for(int i=0;i<=1100;++i)
  {
   const Point p=line.at(line.length()*i/1100.).p;
   assert(p.x<415. && p.y>-430. && p.y<250.); // rail, front wall and stairs
   assert(std::abs(p.x)>140. || std::abs(p.y-100.)>93.); // poker table
   for(auto c:furniture) assert((p-c.center).length()>c.radius+33.);
   if(!east) west.push_back(p);
   else for(auto other:west) assert((p-other).length()>76.); // any relative timing
  }
 }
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

int main()
{
 clearance();
 for(bool east:{false,true})
 {
  for(int fps:{15,20,30,60,90}) run(east,fps);
  yieldToPlayer(east);
 }
}
