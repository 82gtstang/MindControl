#include "RavenKeepPlan.h"
#include "RavenCitadelPlan.h"
#include "FrontierPlan.h"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
using RavenCitadel::Part;
using RavenCitadel::Finish;
using RavenCitadel::Point;
using RavenCitadel::Degrees;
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
struct Ornament
{
 Part p;
 double ax,ay,c,s;
 // Project a 44 cm radius cylinder into the local axes of the decoration.
 // Allow only the stair noses beneath the shins, never a false ceiling.
 bool clear(double x,double y,double z) const
 {
  const double dz=z+120.-p.z;
  if(std::abs(dz)>74.+.5*(std::abs(s)*p.dx+std::abs(c)*p.dz))return true;
  x-=p.x;y-=p.y;
  if(std::abs(y*ax-x*ay)>p.dy*.5+44.)return true;
  const double dx=x*ax+y*ay;
  return std::abs(dx*c+dz*s)>p.dx*.5+44.*std::abs(c)+74.*std::abs(s) ||
         std::abs(dz*c-dx*s)>p.dz*.5+44.*std::abs(s)+74.*std::abs(c);
 }
};
std::vector<Ornament> ornaments;
int samples=0;

// Conservative upright hero, including a small clearance margin. Use the
// actual oriented boxes, cylinder radii and tilted ramp tops from Build.
void check(double x,double y,double feet)
{
 ++samples;
 if(feet>=RavenCitadel::Inner::First && feet<=RavenCitadel::HighStairs::Bridges)
  for(const auto& part:ornaments)assert(part.clear(x,y,feet));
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

namespace RavenCitadel::Inner
{
void verify()
{
 int count=0,ramps=0;
 double peak=0.,west=Ward[0].x,east=west,north=Ward[0].y,south=north;
 RavenCitadel::Build([&](Part p)
 {
  ++count;
  if(!Solid(p.kind))
  {
   const double s=std::sin(p.pitch/Degrees),c=std::cos(p.pitch/Degrees);
   const double span=.5*(std::abs(s)*p.dx+std::abs(c)*p.dz);
   if(p.z+span>=First && p.z-span<=HighStairs::Bridges+194.)
    ornaments.push_back({p,std::cos(p.yaw/Degrees),std::sin(p.yaw/Degrees),c,s});
  }
  assert(std::isfinite(p.x+p.y+p.z+p.dx+p.dy+p.dz+p.yaw+p.pitch));
  assert(p.dx>0. && p.dy>0. && p.dz>0.);
  peak=std::max(peak,p.z+p.dz*.5);
  if(p.kind==Finish::Ramp) {++ramps;assert(p.pitch<48. && p.dy>=160.);}
  if(Solid(p.kind)) solids.push_back({p,std::cos(p.yaw/Degrees),std::sin(p.yaw/Degrees)});
 });
 assert(count<7900 && solids.size()<2100 && ramps==26+HighStairs::OuterRuns+HighStairs::SideRuns);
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
 assert(Lookout>8612. && std::abs(peak-7.*10942.75)<.01);
 // Every new solid reaching the old town must be clear of the roads,
 // homes, gate sentries, fifth-floor chamber and basement stairwell.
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
 // Start where the lower keep arrives. Check projected floor joins every
 // twelve centimetres and on both sides of each flight's centreline.
 Point here{460.,500.};
 path(here,{460.,680.},First);
 path({460.,680.},{0.,680.},First);
 path({0.,680.},{0.,0.},First);
 // Follow the blue runner straight ahead from the lower keep to the stair.
 for(double side:{-44.,0.,44.})
 {
  const double y=FarTurn(0)+99.+side;
  path({460.+side,500.},{460.+side,y},First);
  path({460.+side,y},{FlightX(0)+side,y},First);
  path({FlightX(0)+side,y},{FlightX(0)+side,FarTurn(0)},First);
 }
 for(int i=0;i<16;++i)
 {
  const double z=First+i*Rise,dir=FlightSign(i),x=FlightX(i);
  const auto& tier=Halls[TierIndex(i)];
  assert(std::abs(x)>=tier.x-525.);
  const double start=dir<0.?FarTurn(i):NearTurn,end=dir<0.?NearTurn:FarTurn(i);
  const double landing=start-dir*99.;
  if(i==tier.from)
  {
   path({0.,0.},{0.,landing},z);
   path({0.,landing},{x,landing},z);
  }
  else
  {
   path(here,{here.x,landing},z);
   path({here.x,landing},{x,landing},z);
  }
  for(double offset:{-49.,0.,49.})
  {
   path({x+offset,landing},{x+offset,start},z);
   if(i<8) path({x+offset,start},{x+offset,end},z,Rise);
   else
   {
    const Point cap{x+offset,end-dir*60.};
    path({x+offset,start},cap,z,Rise-22.);
    path(cap,{x+offset,end},z+Rise-22.,22.);
   }
   path({x+offset,end},{x+offset,end+dir*91.},z+Rise);
  }
  here={x,end};
  if(i+1==tier.to)
  {
   path(here,{x,0.},z+Rise);
   path({x,0.},{0.,0.},z+Rise);
  }
  // Each inhabited level has a door off its own side aisle.
  const double room=WallSign(i)*(tier.x-405.);
  if(i==tier.from && i>0) path({0.,0.},{room,0.},z);
  else
  {
   const double aisle=WallSign(i)*(tier.x-707.);
   path({x,landing},{aisle,landing},z);
   path({aisle,landing},{aisle,0.},z);
   path({aisle,0.},{room,0.},z);
  }
  path({room,0.},{room,-FarTurn(i)+48.},z);
 }
 path({0.,0.},{0.,640.},Lookout);
 path({0.,640.},{460.,640.},Lookout);
 path({0.,640.},{-320.,640.},Lookout);
 path({-320.,640.},{-320.,-640.},Lookout);
 // Verify that each successive setback has open doors on all four
 // faces and that its parapet still leaves room for a standing hero.
 for(int i=1;i<4;++i)
 {
  const auto& h=Halls[i];
  const double z=First+h.from*Rise;
  for(double side:{-1.,1.})
  {
   path({0.,0.},{0.,side*(h.y+117.)},z);
   path({0.,0.},{side*(h.x+117.),0.},z);
  }
 }
 // Cross both side portals from inside the hall and follow every span
 // around the curtain, including the covered Gravehollow crossing.
 path({FlightX(2),NearTurn},{FlightX(2),0.},Walk);
 path({FlightX(2),0.},{0.,0.},Walk);
 path({0.,-626.},{0.,626.},Walk);
 for(auto link:Links)
 {
  const Point sill=local(link.b);
  const double sign=sill.y<0.?-1.:1.;
  path({0.,sign*626.},{0.,sign*1730.},Walk);
  path({0.,sign*1730.},{sill.x,sign*1730.},Walk);
  path({sill.x,sign*1730.},local(link.a),Walk);
  // The narrowest point is the pair of stone door jambs. Check an
  // additional metre of useful walking width through each pair and bend.
  for(double offset:{-50.,50.})
  {
   path({FlightX(2),offset},{offset,offset},Walk);
   path({offset,offset},{offset,sign*1730.+offset},Walk);
   path({offset,sign*1730.+offset},{sill.x+offset,sign*1730.+offset},Walk);
   path({sill.x+offset,sign*1730.+offset},{sill.x+offset,sign*2200.},Walk);
  }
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
 std::cout<<count<<" instances, "<<solids.size()<<" colliders, "<<peak/100.<<" m finial\n";
}
}

namespace
{
void stairRoute()
{
 using namespace RavenCitadel;
 namespace S=RavenCitadel::HighStairs;
 static_assert(S::Roof==LiftStops[6].z && S::Court==LiftStops[7].z && S::Bridges==LiftStops[8].z);
 static_assert(S::OuterRise/S::RunY<.51 && S::SideRise/(S::Right-S::Left)<.51);
 // Sample contiguous routes at 12 cm or less, including both sides of
 // each turn. Each route goes from the old roof all the way to all spans.
 for(double offset:{-92.,0.,92.})
 {
  Point here{0.,640.};
  double z=S::Roof;
  const auto go=[&](Point to,double rise=0.)
  {
   path(here,to,z,rise);
   here=to;
   z+=rise;
  };
  go({offset,640.});
  for(int i=0;i<S::OuterRuns;++i)
  {
   go({offset,S::Y(i)});
   go({offset,S::Y(i)+S::RunY},S::OuterRise);
  }
  assert(z==S::Court);
  // The lift approach also has a route around the slab opening.
  const Point bend{406.+offset,660.};
  path({0.,0.},bend,z);
  path(bend,{bend.x,S::Near+offset},z);
  path({bend.x,S::Near+offset},{S::Left,S::Near+offset},z);
  go({offset,S::Near+offset});
  for(int i=0;i<S::SideRuns;++i)
  {
   go({S::Start(i),S::Lane(i)+offset});
   go({S::Start(i+1),S::Lane(i)+offset},S::SideRise);
   go({S::Turn(i)+offset,S::Lane(i)+offset});
   if(i+1<S::SideRuns)go({S::Turn(i)+offset,S::Lane(i+1)+offset});
  }
  assert(z==S::Bridges);
  go({here.x,11900.});
  for(auto link:Links)
  {
   const auto opening=local(link.b);
   const double aisle=opening.y<0.?-11900.:11900.;
   path(here,{offset,11900.},z);
   path({offset,11900.},{offset,aisle},z);
   path({offset,aisle},{opening.x+offset,aisle},z);
   path({opening.x+offset,aisle},{opening.x+offset,local(link.a).y},z);
  }
 }
 // The eight long sides of the roof-to-court runs, the twenty return
 // sides and the six exposed cut edges must all have substantial guards.
 int ramps=0,guards=0,trim=0,openings=0;
 HighStairs::Build<Part>([&](Part p)
 {
  if(p.kind==Finish::Ramp)
  {
   ++ramps;
   assert(p.pitch>0. && p.pitch<30. && p.dy>=380.);
   assert(p.y-p.dx*.5>300.);
  }
  if(p.kind==Finish::Rail && p.pitch!=0.){++guards;assert(p.dz>=150.);}
  if(p.kind==Finish::Gold)++trim;
 });
 assert(ramps==S::OuterRuns+S::SideRuns && guards==2*ramps && trim>guards);
 for(const auto& solid:solids)
 {
  const auto& p=solid.box;
  if(p.kind==Finish::Rail && p.dz==118. &&
     (p.z==S::Court+59. || p.z==S::Bridges+59.))++openings;
 }
 assert(openings==6);
}
}

namespace
{
void keepRoute()
{
 using namespace RavenKeep;
 static_assert(5.*Storey==RavenCitadel::Inner::First);
 static_assert(Hinge-Span<=-2040.-70.); // Beyond the outer edge of the trench.
 assert(!Approach(-2400.,0.,3200.) && !Approach(-1000.,950.,100.));
 for(double starting:{-4100.,650.})
 {
  // Simulate coming from either side at a canter, allowing a timer tick
  // before the mechanism starts. It must be flat before the leading foot.
  const double dx=starting<0.?56.:-56.;
  double angle=82.;
  for(double x=starting;dx>0.?x<Hinge-Span-44.:x>Hinge+44.;x+=dx)
   if(Approach(x,0.,96.))angle=std::max(0.,angle-OpenSpeed*.05);
  assert(angle==0.);
 }
 int count=0,ramps=0;
 const auto add=[](Part p)
 {
  if(RavenCitadel::Solid(p.kind))solids.push_back({p,std::cos(p.yaw/Degrees),std::sin(p.yaw/Degrees)});
 };
 RavenKeep::Build([&](Part p)
 {
  ++count;
  assert(p.dx>0. && p.dy>0. && p.dz>0.);
  if(p.kind==F::Ramp)
  {
   ++ramps;
   assert(p.pitch>0. && p.pitch<35. && p.dy>=190.);
  }
  add(p);
 });
 assert(count<720 && ramps==6);
 add({F::Oak,Hinge-Span*.5,0.,0.,Span,440.,25.});
 // Gate lintel, straight passage, lift and the open cellar threshold.
 add({F::Stone,-1200.,0.,590.,200.,690.,220.});
 path({Hinge-Span,0.},{-1261.,0.},12.5);
 path({-1260.,0.},{-760.,0.},14.);
 path({-750.,0.},{0.,0.},0.);
 path({-500.,0.},{-500.,56.},0.);
 path({0.,0.},{128.,0.},0.);
 path({128.,0.},{128.,-315.},0.);
 path({0.,0.},{230.,0.},0.);
 path({230.,0.},{230.,476.},0.);
 path({128.,-315.},{-600.,-315.},0.);
 path({-600.,0.},{-600.,-565.},0.);
 path({-600.,-565.},{-470.,-565.},0.);
 // Ascend around the outside of the keep at three different offsets.
 for(int i=0;i<5;++i)
 {
  const auto& run=Flights[i];
  const double z=i*Storey;
  for(double side:{-44.,0.,44.})
  {
   const Point a{run.x+side*run.ty,run.y-side*run.tx};
   const Point b{a.x+run.tx*run.length,a.y+run.ty*run.length};
   path({a.x-100.*run.tx,a.y-100.*run.ty},a,z);
   if(i==3)
   {
    const Point cap{b.x-60.,b.y};
    path(a,cap,z,Storey-22.);
    path(cap,b,z+Storey-22.,22.);
   }
   else path(a,b,z,Storey);
   path(b,{b.x+100.*run.tx,b.y+100.*run.ty},z+Storey);
  }
 }
 const auto walk=[](double z,std::initializer_list<Point> points)
 {
  auto from=*points.begin();
  for(auto to:points){path(from,to,z);from=to;}
 };
 walk(Storey,{{330.,-565.},{600.,-565.},{600.,-420.}});
 walk(Storey,{{600.,-565.},{410.,-565.},{410.,178.},{-115.,178.}});
 walk(2.*Storey,{{600.,280.},{600.,565.},{430.,565.}});
 walk(2.*Storey,{{600.,280.},{600.,370.},{406.,370.},{406.,354.},{-80.,354.},{-80.,-380.},{-481.,-380.}});
 walk(3.*Storey,{{-430.,565.},{-588.,565.},{-588.,-565.},{-310.,-565.}});
 walk(3.*Storey,{{-588.,-185.},{208.,-185.},{208.,262.}});
 walk(4.*Storey,{{240.,-565.},{460.,-565.},{460.,-435.}});
 // Room to push the shelf when shut, slide it, pass through the opening,
 // collect the treasure, and reach the reading room through its own door.
 add({F::Oak,-380.,-100.,4.*Storey+130.,42.,360.,260.});
 walk(4.*Storey,{{460.,-565.},{295.,-565.},{295.,-100.},{-304.,-100.}});
 solids.pop_back();
 add({F::Oak,-380.,275.,4.*Storey+130.,42.,360.,260.});
 add({F::Oak,-600.,-100.,4.*Storey+36.,95.,80.,72.});
 walk(4.*Storey,{{-304.,-100.},{-489.,-100.},{85.,-100.},{85.,450.}});
 walk(5.*Storey,{{460.,500.},{460.,680.},{0.,680.},{0.,0.}});
 int fallback=0;
 RavenKeep::Build([&](Part p){if(p.kind==F::Ramp)++fallback;},false);
 assert(fallback==5);
 std::cout<<count<<" keep instances, entrance to gallery and secret chamber clear\n";
}
}

// Check the alternate host plan used by Blender interiors, not just the
// fallback. Each top lane must pass through a slab on BOTH sides, and
// the inner lane and exit landing must still have continuous support.
void furnishedCastle()
{
 using namespace RavenCitadel;
 constexpr double receiving[]={37240.,49560.,61880.};
 int openings=0,ramps=0;
 std::vector<Part> parts;
 Build([&](Part p)
 {
  if(Solid(p.kind))parts.push_back(p);
  if(p.kind==Finish::Paving && p.x==1750. && p.dx==3000.)++openings;
 },7u,true);
 assert(openings==9);
 for(double z:receiving)for(double side:{-1.,1.})
 {
  auto flat=[&](double x,double y)
  {
   for(const auto& p:parts)
    if(p.kind==Finish::Paving && p.yaw==0. && std::abs(p.z+p.dz*.5-z)<.001 &&
       std::abs(x-p.x)<=p.dx*.5 && std::abs(y-p.y)<=p.dy*.5)return true;
   return false;
  };
  for(double x=254.;x<3250.;x+=10.)
  {
   assert(!flat(x,side*2540.));
   assert(flat(x,side*2220.));
  }
  for(double x=0.;x<=250.;x+=10.)assert(flat(x,side*2540.));
 }
 RavenKeep::Build([&](Part p){if(p.kind==Finish::Ramp)++ramps;},true,31u);
 assert(ramps==6);
}


int main()
{
 furnishedCastle();
 using namespace RavenCitadel;
 Inner::verify();
 stairRoute();
 // Surface reservations include the dungeon ramps, south escape tunnel,
 // existing inn and main road. The high bridges span the travel routes.
 constexpr Point crypts[]={{-4900,1200},{-12600,14800},{-4900,34000},{14300,20400},{31600,10500},
                          {25000,-4000},{-41000,-12900},{-27400,-27600},{-300,-10500},{28800,-22800}};
 for(auto footing:Foundations)
 {
  const auto p=footing.site;
  const double radius=footing.radius;
  assert(Frontier::TrailDistance({p.x,p.y})>radius+900.);
  assert(std::abs(p.y)>radius+650.);
  assert(RavenPlan::Dist2(p,RavenPlan::Inn)>RavenPlan::Sq(radius+1600.));
  assert(RavenPlan::Dist2(p,{-8500.,-68000.})>RavenPlan::Sq(radius+4500.));
  for(auto q:crypts)
  {
   const double along=std::clamp(p.x,q.x-1000.,q.x+4000.);
   assert(RavenPlan::Dist2(p,{along,q.y})>RavenPlan::Sq(radius+680.));
  }
 }
 static_assert(sizeof(LiftStops)/sizeof(*LiftStops)==12);
 static_assert(LiftStops[0].z==-360. && LiftStops[1].z==0. && LiftStops[11].z==Lookout);
 for(auto stop:LiftStops)
 {
  const auto point=local({stop.x,stop.y});
  if(stop.z>=Inner::First) check(point.x,point.y,stop.z);
  for(const auto& s:solids)
  {
   const auto& p=s.box;
   if(p.z+p.dz*.5>stop.z+10. && p.z-p.dz*.5<stop.z+200.) assert(s.edge(point.x,point.y)>200.);
  }
 }
 double xa=Ward[0].x,xb=xa,ya=Ward[0].y,yb=ya;
 for(auto p:Ward)
 {
  xa=std::min(xa,p.x);xb=std::max(xb,p.x);ya=std::min(ya,p.y);yb=std::max(yb,p.y);
 }
 assert(xb-xa==95900. && yb-ya==158900.);
 for(std::size_t i=1;i<sizeof(Ward)/sizeof(*Ward);++i)
  path(local(Ward[i-1]),local(Ward[i]),Walk);
 for(auto link:Links)
 {
  const auto start=local(link.b);
  const double sign=start.y<0.?-1.:1.;
  path({0.,0.},{0.,sign*11900.},Walk);
  path({0.,sign*11900.},{start.x,sign*11900.},Walk);
  path({start.x,sign*11900.},local(link.a),Walk);
 }
 // Verify the side doors on every upper tier, all crown approaches,
 // and each of the human-sized stone steps up to the throne.
 for(int i=1;i<4;++i)
 {
  const auto& h=Halls[i];
  const double z=First+Scale*h.from*Inner::Rise;
  for(double sign:{-1.,1.})
  {
   path({0.,0.},{0.,sign*(h.y+600.)},z);
   path({0.,0.},{sign*(h.x+600.),0.},z);
  }
 }
 path({0.,0.},{0.,5270.},Lookout);
 path({0.,0.},{-5690.,0.},Lookout);
 path({0.,0.},{-5840.,0.},First);
 for(int step=0;step<8;++step) check(-5960.-100.*step,0.,First+18.*(step+1));
 path({-6780.,0.},{-7310.,0.},First+144.);
 for(auto wing:Wing)
 {
  const double sign=wing.y<0.?-1.:1.,x=wing.x-RavenPlan::Castle.x,y=wing.y;
  const auto at=[&](double u,double v){return Point{x+u*sign,y+v*sign};};
  path(at(-3850.,-wing.hy),at(-3850.,-4900.),Walk);
  path(at(-3850.,-4900.),at(3400.,-4900.),Walk);
  path(at(3400.,-4900.),at(3400.,-3900.),Walk);
  path(at(3400.,-3900.),at(3400.,1900.),Walk,WingGallery-Walk);
  path(at(3400.,1900.),at(3400.,4720.),WingGallery);
  path(at(3400.,4720.),at(-4200.,4720.),WingGallery);
 }
 keepRoute();
 std::cout<<samples<<" supported samples, "<<(xb-xa)/100.<<" x "<<(yb-ya)/100.
          <<" m ward, "<<Lookout/100.<<" m walkable lookout\n";
}
