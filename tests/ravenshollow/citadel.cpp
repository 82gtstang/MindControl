#include "RavenCitadelPlan.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
using namespace RavenCitadel;
struct SolidPart
{
 Part box;
 double ax,ay;
 // Signed distance from a point on the horizontal plane to the nearest
 // outside face. Inclined ramps are checked separately at their tread.
 double edge(double x,double y) const
 {
  const double dx=x-box.x,dy=y-box.y;
  if(box.kind==Finish::Drum) return std::hypot(dx,dy)-box.dx*.5;
  const double a=std::abs(dx*ax+dy*ay)-box.dx*.5,b=std::abs(dy*ax-dx*ay)-box.dy*.5;
  return std::max(a,b)<=0.?std::max(a,b):std::hypot(std::max(a,0.),std::max(b,0.));
 }
};
std::vector<SolidPart> solids;
int samples=0;

// Conservative upright hero, including a small clearance margin. Use the
// actual oriented boxes, cylinder radii and tilted ramp tops from Build.
void check(double x,double y,double feet)
{
 ++samples;
 bool floor=false;
 for(const auto& solid:solids)
 {
  const auto& p=solid.box;
  if(p.kind==Finish::Ramp)
  {
   const double pitch=p.pitch/Degrees,c=std::cos(pitch);
   const double u=solid.ax*(x-p.x)+solid.ay*(y-p.y)+.5*p.dz*std::sin(pitch);
   const double v=solid.ax*(y-p.y)-solid.ay*(x-p.x);
   if(std::abs(u)>p.dx*c*.5+.001 || std::abs(v)>p.dy*.5) continue;
   const double height=p.z+p.dz*.5*c+u*std::tan(pitch);
   if(std::abs(height-feet)<.01) floor=true;
   else assert(height<feet || height>feet+220.);
   continue;
  }
  const double top=p.z+p.dz*.5;
  if(top<feet-.01 || top-p.dz>=feet+194.) continue;
  const double distance=solid.edge(x,y);
  if(std::abs(top-feet)<.01 && distance<=.01) floor=true;
  if(distance<44. && top>feet+23.)
  {
   std::cerr<<"blocked at "<<x<<','<<y<<','<<feet<<" by "<<p.x<<','<<p.y<<','<<p.z<<'\n';
   std::abort();
  }
 }
 if(!floor)
 {
  std::cerr<<"no floor at "<<x<<','<<y<<','<<feet<<'\n';
  std::abort();
 }
}
void path(Point a,Point b,double z,double rise=0.)
{
 const int n=1+int(std::sqrt(RavenPlan::Dist2(a,b))/12.);
 for(int i=0;i<=n;++i)
 {
  const double t=double(i)/n;
  check(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,z+rise*t);
 }
}
Point local(Point p) {return {p.x-RavenPlan::Castle.x,p.y-RavenPlan::Castle.y};}
}

int main()
{
 using namespace RavenCitadel;
 int count=0,ramps=0;
 double peak=0.,west=Ward[0].x,east=west,north=Ward[0].y,south=north;
 Build([&](Part p)
 {
  ++count;
  assert(std::isfinite(p.x+p.y+p.z+p.dx+p.dy+p.dz+p.yaw+p.pitch));
  assert(p.dx>0. && p.dy>0. && p.dz>0.);
  peak=std::max(peak,p.z+p.dz*.5);
  assert(p.z-p.dz*.5-std::abs(p.dx*std::sin(p.pitch/Degrees))*.5>=900.);
  if(p.kind==Finish::Ramp) {++ramps;assert(p.pitch<48. && p.dy>=160.);}
  if(Solid(p.kind)) solids.push_back({p,std::cos(p.yaw/Degrees),std::sin(p.yaw/Degrees)});
 });
 assert(count<3300 && solids.size()<1000 && ramps==16);
 for(Point p:Ward)
 {
  west=std::min(west,p.x);east=std::max(east,p.x);
  north=std::max(north,p.y);south=std::min(south,p.y);
  // Raised junctions need solid support, not floating walkways.
  check(local(p).x,local(p).y,Walk);
 }
 // Frontier castles have 110 m curtains and 36 x 39.2 m central keeps.
 // Their tallest point including the bell spire is 86.12 m above grade.
 assert(east-west>11000. && north-south>11000.);
 assert(Halls[0].x*2.>3600. && Halls[0].y*2.>3920.);
 assert(Lookout>8612. && peak>Lookout+1000.);
 // Nothing new below the line of the old tower tops. Check conservative
 // house bounds, the road, sentries, fifth-floor chamber and old stairwell.
 for(const auto& solid:solids)
 {
  const auto& p=solid.box;
  const double bottom=p.z-p.dz*.5;
  if(bottom<1760.)
  {
   assert(solid.edge(-1260.,0.)>450.);
   assert(solid.edge(-380.,-100.)>280.);
   assert(solid.edge(460.,500.)>95.);
  }
  for(auto house:RavenPlan::Homes)
  {
   Point centre=local(house.pos);
   if(bottom<house.floors*320.+700.) assert(solid.edge(centre.x,centre.y)>960.);
  }
 }
 // Climb from the original fifth-storey flight to every landing and the
 // highest lookout. The directions alternate at each open turn.
 Point here{460.,500.};
 for(int i=0;i<16;++i)
 {
  const double z=First+i*Rise,dir=FlightSign(i),x=FlightX(i);
  path(here,{here.x,-dir*626.},z);
  path({here.x,-dir*626.},{x,-dir*626.},z);
  path({x,-dir*626.},{x,-dir*500.},z);
  here={x,dir*500.};
  path({x,-dir*500.},here,z,Rise);
 }
 path(here,{460.,640.},Lookout);
 path({460.,640.},{-600.,640.},Lookout);
 path({-600.,640.},{-600.,-640.},Lookout);
 // Verify that each successive setback has open doors on all four
 // faces and that its parapet still leaves room for a standing hero.
 for(int i=1;i<4;++i)
 {
  const auto& h=Halls[i];
  const double z=First+h.from*Rise;
  for(double side:{-1.,1.})
  {
   path({0.,0.},{0.,side*(h.y+117.)},z);
   path({side<0.?0.:839.,0.},{side*(h.x+117.),0.},z);
  }
 }
 // Cross both side portals from inside the hall and follow every span
 // around the curtain, including the covered Gravehollow crossing.
 path({635.,-500.},{635.,-626.},Walk);
 path({635.,-626.},{0.,-626.},Walk);
 path({0.,-626.},{0.,626.},Walk);
 for(auto link:Links)
 {
  const Point sill=local(link.b);
  const double sign=sill.y<0.?-1.:1.;
  path({0.,sign*626.},{0.,sign*1730.},Walk);
  path({0.,sign*1730.},{sill.x,sign*1730.},Walk);
  path({sill.x,sign*1730.},local(link.a),Walk);
 }
 const auto width=[](Point a,Point b)
 {
  const double length=std::sqrt(RavenPlan::Dist2(a,b));
  for(double offset:{-74.,0.,74.})
  {
   const double dx=(b.y-a.y)*offset/length,dy=(a.x-b.x)*offset/length;
   path({a.x+dx,a.y+dy},{b.x+dx,b.y+dy},Walk);
  }
 };
 for(auto link:Links) width(local(link.a),local(link.b));
 for(std::size_t i=1;i<sizeof(Ward)/sizeof(*Ward);++i)
  width(local(Ward[i-1]),local(Ward[i]));
 std::cout<<count<<" instances, "<<solids.size()<<" colliders, "<<samples<<" supported samples, "
          <<(east-west)/100.<<" x "<<(north-south)/100.<<" m ward, "<<Lookout/100.
          <<" m walkable lookout, "<<peak/100.<<" m finial\n";
}
