#include "RavenCavePlan.h"
#include "RavenMouth.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
using namespace RavenCave;
using F=Finish;
struct Axis {double x,y,z;};
struct Body
{
 Part p;
 Axis axes[3];
 double ex,ey,ez;
 explicit Body(Part item):p(item)
 {
  const double a=p.yaw/Degrees,b=p.pitch/Degrees,c=p.roll/Degrees;
  const double cy=std::cos(a),sy=std::sin(a),cp=std::cos(b),sp=std::sin(b),cr=std::cos(c),sr=std::sin(c);
  axes[0]={cp*cy,cp*sy,sp};
  axes[1]={sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp};
  axes[2]={-cr*sp*cy-sr*sy,cy*sr-cr*sp*sy,cr*cp};
  ex=.5*(p.dx*std::abs(axes[0].x)+p.dy*std::abs(axes[1].x)+p.dz*std::abs(axes[2].x));
  ey=.5*(p.dx*std::abs(axes[0].y)+p.dy*std::abs(axes[1].y)+p.dz*std::abs(axes[2].y));
  ez=.5*(p.dx*std::abs(axes[0].z)+p.dy*std::abs(axes[1].z)+p.dz*std::abs(axes[2].z));
 }
 // Bound even the rounded rocks by their oriented boxes. Walkers
 // following the tested lanes can never hit a bulging side or low spur.
 double distance2(double x,double y,double z) const
 {
  const double extent[]={p.dx*.5,p.dy*.5,p.dz*.5};
  double sum=0.;
  for(int i=0;i<3;++i)
  {
   const Axis v=axes[i];
   const double excess=std::abs((x-p.x)*v.x+(y-p.y)*v.y+(z-p.z)*v.z)-extent[i];
   if(excess>0.) sum+=excess*excess;
  }
  return sum;
 }
};
std::vector<Body> parts;
int samples=0;
void check(double x,double y)
{
 ++samples;
 const double floor=FloorZ(y);
 assert(Inside(x,y,floor+96.));
 bool supported=false,covered=false;
 for(const Body& body:parts)
 {
  const auto& p=body.p;
  if(std::abs(p.y-y)>body.ey+50. || std::abs(p.x-x)>body.ex+50.) continue;
  if(p.kind==F::Paving)
  {
   const double a=p.pitch/Degrees;
   const double topY=p.y+.5*p.dz*std::sin(a),along=topY-y;
   if(std::abs(along)>.5*p.dx*std::cos(a)+.001 || std::abs(p.x-x)>.5*p.dy)continue;
   const double z=p.z+.5*p.dz*std::cos(a)+along*std::tan(a);
   assert(std::abs(z-floor)<.001);
   supported=true;
   continue;
  }
  if(p.kind==F::Stone && p.z>floor+320. && std::abs(p.x-x)<=body.ex+.001 &&
     std::abs(p.y-y)<=body.ey+.001 && p.yaw==0.) covered=true;
  if(p.z+body.ez<floor+5. || p.z-body.ez>floor+258.) continue;
  for(int offset=52;offset<=212;offset+=20)
   if(body.distance2(x,y,floor+offset)<46.*46.)
   {
    std::cerr<<"Obstruction at "<<x<<","<<y<<","<<floor<<" by "<<int(p.kind)
             <<" at "<<p.x<<","<<p.y<<","<<p.z<<"\n";
    std::abort();
   }
 }
 assert(supported);
 assert(covered==(y>=RavenMouth::Lip));
}
void checkWalls(double y)
{
 // Sweep both edges of the playable floor. The underlying stone must be
 // continuous, even where two banks turn sharply or boulders are sparse.
 for(double side:{-1.,1.})
 {
  const double x=CenterX(y)+side*(HalfWidth(y)+2.);
  const double z=FloorZ(y)+180.;
  bool blocked=false;
  for(const auto& body:parts)
   if(body.p.kind==F::Stone && std::abs(body.p.y-y)<=body.ey+.001 &&
      body.distance2(x,y,z)<.001) {blocked=true;break;}
  assert(blocked);
 }
}
}

int main()
{
 using namespace RavenCave;
 int rocks=0,crystals=0,slabs=0;
 Build([&](Part p)
 {
  assert(std::isfinite(p.x+p.y+p.z+p.dx+p.dy+p.dz+p.yaw+p.pitch+p.roll));
  assert(p.dx>0. && p.dy>0. && p.dz>0.);
  if(p.kind==F::Rock){++rocks;assert(Solid(p.kind));}
  if(p.kind==F::Crystal) ++crystals;
  if(p.kind==F::Paving)
  {
   ++slabs;
   assert(Solid(p.kind) && p.yaw==-90. && std::abs(p.pitch)<23.);
  }
  parts.emplace_back(p);
  const auto& body=parts.back();
  // Conservative envelopes include both the 40 m ramps and all of the
  // vault floor, with room for the dungeon's outer wall and lintel.
  for(RavenPlan::Point mouth: {RavenPlan::Point{-4900,1200},{-12600,14800},{-4900,34000},
    {14300,20400},{31600,10500},{25000,-4000},{-41000,-12900},{-27400,-27600},
    {-300,-10500},{28800,-22800}})
  {
   const double x=RavenPlan::Castle.x+p.x;
   assert(x+body.ex<mouth.x-100. || x-body.ex>mouth.x+22500. || std::abs(p.y-mouth.y)>body.ey+4770.);
  }
  // The first doorstep is exactly flush with the prison floor.
  assert(p.y+body.ey<=StartY+.001);
 });
 assert(parts.size()<2400 && rocks>300 && crystals>=105 && slabs>100);
 assert(CenterX(StartY)==0. && HalfWidth(StartY)==210. && FloorZ(StartY)==-2000.);
 assert(CenterX(ExitY)==0. && ExitY==RavenMouth::End && FloorZ(ExitY)==ExitZ);
 assert(RavenMouth::Grade(0.,ExitY,0.)==ExitZ);
 assert(!Inside(0.,-4200.,-2000.) && !Inside(0.,-68200.,780.));
 assert(!Inside(0.,-61500.,1000.) && !Inside(2200.,-65300.,780.));
 for(double y=StartY;y>=ExitY;y-=10.)
 {
  for(double side:{-65.,0.,65.}) check(CenterX(y)+side,y);
  if(y>=RavenMouth::Lip) checkWalls(y);
  if(y<RavenMouth::Start && y>RavenMouth::End)
  {
   assert(CenterX(y)==0. && HalfWidth(y)==RavenMouth::Half);
   assert(RavenMouth::Cut(0.,y));
   if(y>=RavenMouth::Lip) assert(RavenMouth::Bank(y)-FloorZ(y)>430.);
  }
 }
 for(double d=5450.;d<65300.;d+=1700.)
 {
  bool guide=false;
  for(const auto& b:parts)
   if(b.p.kind==F::Crystal && std::abs(d+b.p.y)<10. &&
      std::abs(b.p.x-CenterX(-d))<=425.) guide=true;
  assert(guide);
 }
 std::cout<<samples<<" cave clearance samples, "<<parts.size()<<" pieces, "<<crystals
          <<" crystal facets, continuous prison floor to hillside exit\n";
}
