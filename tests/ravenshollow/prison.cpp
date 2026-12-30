#include "RavenPrisonPlan.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
using namespace RavenPrison;
using F=Finish;
constexpr double Degrees=57.29577951308232;
std::vector<Part> solids;
int samples=0;

// Segment swept by the centre of a radius-44 upright capsule, 194 cm tall.
// The two ramps and the inclined roof use their actual rotated top/bottom.
bool touches(const Part& p,double x,double y,double feet)
{
 assert(p.pitch==0. && p.roll==0.);
 const double a=p.yaw/Degrees,c=std::cos(a),s=std::sin(a);
 const double u=std::max(0.,std::abs((x-p.x)*c+(y-p.y)*s)-p.dx*.5);
 const double v=std::max(0.,std::abs((y-p.y)*c-(x-p.x)*s)-p.dy*.5);
 const double w=std::max({0.,p.z-p.dz*.5-(feet+150.),feet+44.-p.z-p.dz*.5});
 return u*u+v*v+w*w<44.*44.-.0001;
}

void check(double x,double y,double feet)
{
 ++samples;
 assert(InPrison(x,y,feet));
 bool supported=false;
 for(const Part& p:solids)
 {
  if(p.kind==F::Gate || p.kind==F::Seal) continue;
  if(p.pitch!=0.)
  {
   assert(p.yaw==90.);
   const double a=p.pitch/Degrees,c=std::cos(a),s=std::sin(a);
   const bool roof=p.kind!=F::Ramp;
   const double half=p.dz*(roof?-.5:.5);
   const double along=y-p.y+half*s,span=p.dx*c*.5;
   if(std::abs(x-p.x)>p.dy*.5+44. || std::abs(along)>span+44.) continue;
   if(roof)
   {
    const double underside=p.z+half*c+std::max(-span,along-44.)*std::tan(a);
    assert(underside>=feet+194.);
   }
   else if(std::abs(along)<=span+.001 && std::abs(x-p.x)<=p.dy*.5)
   {
    const double top=p.z+half*c+along*std::tan(a);
    assert(std::abs(top-feet)<.001);
    supported=true;
   }
   continue;
  }
  if(p.kind==F::Paving && std::abs(x-p.x)<=p.dx*.5 && std::abs(y-p.y)<=p.dy*.5 &&
     std::abs(p.z+p.dz*.5-feet)<.001) supported=true;
  // At the upper join the forward edge of the landing supports the capsule
  // for a few centimetres while the character starts down the incline.
  if(touches(p,x,y,feet) && !(p.kind==F::Paving && p.z+p.dz*.5<feet+24.))
  {
   std::cerr<<"Blocked at "<<x<<','<<y<<','<<feet<<" by "<<p.x<<','<<p.y<<','<<p.z<<'\n';
   std::abort();
  }
 }
 if(!supported)
 {
  std::cerr<<"Missing floor at "<<x<<','<<y<<','<<feet<<'\n';
  std::abort();
 }
}

void line(double x,double y1,double z1,double y2,double z2)
{
 const int n=1+int(std::abs(y2-y1)/7.);
 for(int i=0;i<=n;++i)
 {
  const double t=double(i)/n;
  check(x,y1+(y2-y1)*t,z1+(z2-z1)*t);
 }
}

bool blocked(double x,double y,double feet,F kind)
{
 for(const Part& p:solids)
  if(p.kind==kind && p.pitch==0. && touches(p,x,y,feet)) return true;
 return false;
}
}

int main()
{
 int parts=0,ramps=0,steps=0;
 Build([&](const Part& p)
 {
  ++parts;
  assert(p.dx>0. && p.dy>0. && p.dz>0.);
  assert(std::isfinite(p.x+p.y+p.z+p.dx+p.dy+p.dz+p.yaw+p.pitch+p.roll));
  const double a=p.pitch/Degrees,b=p.yaw/Degrees;
  const double extent=(std::abs(std::sin(b))*(p.dx*std::cos(a)+p.dz*std::abs(std::sin(a)))+
                       std::abs(std::cos(b))*p.dy)*.5;
  assert(p.y-extent>=-4600.001);
  // Do not cut into the moat bed, even above the outer guardrooms.
  if(p.y-extent<=-1380. || std::abs(p.x)>=1380.)
   assert(p.z+(p.dz*std::cos(a)+p.dx*std::abs(std::sin(a)))*.5<-470.);
  if(p.kind==F::Ramp)
  {
   ++ramps;
   assert(p.pitch>0. && p.pitch<45. && p.dy>=300.);
  }
  if(p.kind==F::Tread) {++steps;assert(p.dy>=30.);}
  if(Solid(p.kind)) solids.push_back(p);
 });
 assert(parts<1100 && solids.size()<400 && ramps==2 && steps>=90);

 // Walk from the keep via both flights, including the side lanes, the
 // 90-degree turn and the exact level seam to the independent cave mesh.
 for(double side:{-1.,0.,1.})
 {
  line(370.+side*97.,470.,-360.,-1080.,-1030.);
  line(370.+side*97.,-1080.,-1030.,-1470.,-1030.);
  for(int i=0;i<=80;++i) check(370.+side*97.-i*(370.+side*30.)/80.,-1470.,-1030.);
  line(side*67.,-1470.,-1030.,-2720.,-1030.);
  line(side*106.,-2720.,-1030.,-4440.,-2000.);
  line(side*164.,-4440.,-2000.,-4600.,-2000.);
 }
 // The trench cannot be entered through its side from the upper cellar,
 // nor can the player slip between the landing and the guardroom wall.
 for(double x:{219.,521.})
 {
  for(double y=469.;y>=-1079.;y-=4.)
  {
   if(y>=-700.) assert(blocked(x,y,-360.,F::Stone));
   assert(blocked(x,y,-360.-670.*(470.-y)/1550.,F::Stone));
  }
 }
 for(double y=-2650.;y>=-4600.;y-=7.)
 {
  const double feet=-1030.-970.*std::clamp((-2720.-y)/1720.,0.,1.);
  for(double x:{-211.,211.}) assert(blocked(x,y,feet,F::Stone));
 }
 // Both doors close to the jambs and meet the lintels. A jump cannot
 // escape over the ironwork or clip through the corners of the loose stone.
 for(double lift:{0.,90.,205.}) for(int x=-336;x<=336;x+=4)
 {
  const double z=Floor+lift;
  if(std::abs(x)<=120) assert(blocked(x,GateY,z,F::Gate));
  else assert(blocked(x,GateY,z,F::Iron));
  if(std::abs(x)<=130) assert(blocked(x,SealY,z,F::Seal));
  else assert(blocked(x,SealY,z,F::Stone));
 }
 assert(!Trigger(0.,GateY-72.,Floor));
 assert(!InCell(470.,-2200.,Floor));
 assert(!NearStone(0.,SealY,-360.) && !NearStone(500.,SealY,Floor));
 assert(NearStone(0.,SealY-132.,Floor));
 assert(!InPrison(0.,-1600.,-125.) && !InPrison(0.,-3900.,0.));
 for(double stride:{6.,43.,91.,163.,268.})
 {
  bool latched=false;
  for(double y=-1800.;;y-=stride)
  {
   // Resolve a sprint into the solid wall, then run the gameplay checks.
   const double resolved=std::max(y,SealY+95.);
   if(Trigger(0.,resolved,Floor)) latched=true;
   if(latched) assert(InCell(0.,resolved,Floor+204.));
   if(y<=SealY+95.)
   {
    assert(latched && NearStone(0.,resolved,Floor));
    break;
   }
  }
 }
 std::cout<<"Gaol: "<<parts<<" parts, "<<solids.size()<<" solids, "<<samples<<" clear samples\n";
}
