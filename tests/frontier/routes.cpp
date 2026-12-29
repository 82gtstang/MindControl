#include "FrontierPlan.h"
#include <cassert>
#include <iostream>
#include <iterator>

using namespace Frontier;

namespace
{
constexpr double WalkSpeed=520., CentralRadius=45000.;
constexpr double MainlandPier=9000., PortPier=4500., IslandPier=2800., Deck=Sea+90.+18.;

static_assert(Count==8 && RoadCount==22 && std::size(Isles)==7 && std::size(Ports)==4);

Point shift(Point p,Point direction,double distance)
{
 return {p.x+direction.x*distance,p.y+direction.y*distance};
}

// The direct gap between the nearest edges is a lower bound even for a
// shortcut off the marked roads. Exclude the built-up area on both ends.
void distances()
{
 double central=1.e9,between=1.e9;
 int pairs=0;
 std::vector<Point> reachable{{}};
 const auto known=[&](Point p)
 {
  return std::any_of(reachable.begin(),reachable.end(),[p](Point q){return Span(p,q)<.01;});
 };
 for(int pass=0;pass<RoadCount;++pass)
  for(const auto& road:Roads)
  {
   if(known(road.a) && !known(road.b)) reachable.push_back(road.b);
   if(known(road.b) && !known(road.a)) reachable.push_back(road.a);
  }
 for(const auto& castle:Castles) assert(known(castle));
 for(const auto& port:Ports) assert(known(PortEnd(port)));
 assert(known(NorthDock));
 for(int i=0;i<Count;++i)
 {
  const auto a=Towns[i].center;
  assert(known(a) && InMarket(a.x,a.y));
  central=std::min(central,Span({},a)-CentralRadius-TownRadius);
  for(int j=0;j<i;++j)
  {
   between=std::min(between,Span(a,Towns[j].center)-2.*TownRadius);
   ++pairs;
  }
 }
 assert(pairs==28 && central/WalkSpeed>=1500. && between/WalkSpeed>=1500.);
 std::cout<<"Shortest edge-to-edge walks at 520 cm/s: "<<central/WalkSpeed
          <<" s from the centre, "<<between/WalkSpeed<<" s between new towns\n";
}

void flats()
{
 for(double d=-Core;d<=Core;d+=Step)
  for(Point p: {Point{d,Core},Point{d,-Core},Point{Core,d},Point{-Core,d}})
   assert(Elevation(p)==TownZ);
 // Include the outer vertices of any triangle touching a town boundary.
 const double pad=TownRadius+std::sqrt(2.)*Step;
 for(const auto& town:Towns)
  for(double x=-std::ceil(pad/Step)*Step;x<=pad;x+=Step)
   for(double y=-std::ceil(pad/Step)*Step;y<=pad;y+=Step)
    if(std::hypot(x,y)<=pad)
    {
     const Point p{town.center.x+x,town.center.y+y};
     assert(Elevation(p)==TownZ && std::abs(TownRange(p)-std::hypot(x,y))<.001);
    }
 for(Point beacon:{Isles[BeaconIsle].center,CapeLight()})
 {
  assert(Elevation(beacon)>Sea);
  for(double x=-900.;x<=900.;x+=100.)
   for(double y=-900.;y<=900.;y+=100.)
    if(x*x+y*y<=900.*900.)
     assert(std::abs(Elevation({beacon.x+x,beacon.y+y})-Elevation(beacon))<.001);
 }
}

void coastline()
{
 for(int side:{-1,1})
 {
  // North and south use the fixed mainland limit. East and west trace
  // the signed shoreline drawn on the chart. Sample both sides of it.
  const double limit=side>0?LandNorth:LandSouth;
  for(double y=ShoreY(limit,-1)+Step;y<ShoreY(limit,1)-Step;y+=Step)
   assert(std::abs(CoastDistance({limit,y}))<.001);
  assert(Elevation({limit-side*Step,0.})>Sea);
  assert(Elevation({limit+side*Step,0.})<Sea);
  for(double x=LandSouth+Step;x<LandNorth;x+=Step)
  {
   const double y=ShoreY(x,side);
   assert(y*side>0. && Inside({x,y},1450.));
   assert(Elevation({x,y-side*Step})>Sea);
   assert(Elevation({x,y+side*Step})<Sea);
  }
 }
}

// Use the same two triangles per cell as FFrontierStream. Sampling the
// continuous height function alone would miss grades and breaks in the
// painted route caused by interpolation across diagonal grid cells.
struct Surface {double height,grade,trail;};
Surface ground(Point p)
{
 Point a{std::floor(p.x/Step)*Step,std::floor(p.y/Step)*Step};
 const Point b{a.x+Step,a.y},c{a.x,a.y+Step};
 double u=(p.x-a.x)/Step,v=(p.y-a.y)/Step;
 if(u+v>=1.)
 {
  a={b.x,c.y};
  const double s=u;
  u=1.-v;
  v=1.-s;
 }
 const double z=Elevation(a),dx=Elevation(b)-z,dy=Elevation(c)-z;
 return {z+u*dx+v*dy,std::hypot(dx,dy)/Step,
         (1.-u-v)*TrailCoverage(a)+u*TrailCoverage(b)+v*TrailCoverage(c)};
}

void roads()
{
 assert(Crossings().size()==5);
 for(const auto& bridge:RiverBridges())
 {
  const double deck=RiverLevel(bridge.center.x)+230.;
  assert(ChannelDistance(bridge.center)<.01);
  for(double side:{-1.,1.})
   for(double edge:{-340.,0.,340.})
   {
    const auto end=shift(shift(bridge.center,bridge.axis,3200.*side),{-bridge.axis.y,bridge.axis.x},edge);
    assert(std::abs(ground(end).height-deck)<20.);
   }
 }
 double minCoverage=1.,maxGrade=0.;
 int samples=0;
 for(int index=0;index<RoadCount;++index)
 {
  const auto& road=Roads[index];
  assert(Span(AlongRoad(index,0.),road.a)<.001 && Span(AlongRoad(index,1.),road.b)<.001);
  const double pier=index==17?MainlandPier:index>=18?PortPier:0.;
  // Sample every metre of the same centreline used for the playable road mask.
  for(int k=0;k<FRoadAtlas::Samples;++k)
  {
   const auto a=AlongRoad(index,double(k)/FRoadAtlas::Samples);
   const auto b=AlongRoad(index,double(k+1)/FRoadAtlas::Samples);
   const int steps=std::max(1,int(std::ceil(Span(a,b)/100.)));
   for(int i=0;i<steps;++i)
   {
    const Point p=Between(a,b,double(i)/steps);
    if(Extent(p)<Core) continue;
    ++samples;
    const auto floor=ground(p);
    if(pier>0. && Span(p,road.b)<=pier && floor.height<=Deck) continue;
    minCoverage=std::min(minCoverage,floor.trail);
    bool deck=false;
    for(int site=0;site<2;++site)
    {
     const auto c=Castles[site];
     const double along=site?c.y-p.y:c.x-p.x,across=site?c.x-p.x:c.y-p.y;
     if(along>=5600. && along<=10400. && std::abs(across)<530.) deck=true;
    }
    for(const auto& bridge:RiverBridges())
    {
     const double x=p.x-bridge.center.x,y=p.y-bridge.center.y;
     if(std::abs(x*bridge.axis.x+y*bridge.axis.y)<3200. &&
        std::abs(x*bridge.axis.y-y*bridge.axis.x)<440.) deck=true;
    }
    if(deck) continue;
    assert(floor.height>Sea);
    if(ChannelDistance(p)<WaterWidth(p)) {std::cout<<"gap "<<index<<" "<<p.x<<" "<<p.y<<"\n";assert(false);}
    maxGrade=std::max(maxGrade,floor.grade);
   }
  }
 }
 const double angle=std::atan(maxGrade)*180./std::acos(-1.);
 std::cout<<RoadCount<<" routes, "<<samples<<" samples: "<<angle<<" degrees maximum, "
          <<minCoverage<<" minimum interpolated trail weight\n";
 assert(minCoverage>.90 && angle<48.);
}

void rivers()
{
 for(double x=LandSouth+Step;x<=SpringX;x+=Step)
 {
  Point p{x,RiverY(x)};
  assert(RiverLevel(x)>=RiverLevel(x-Step));
  if(x>LandSouth+9000.) assert(ground(p).height<RiverLevel(x)-55.);
 }
 for(double x:FallsX) assert(RiverLevel(x+800.)>RiverLevel(x-800.)+700.);
 for(int i=0;i<2;++i)
 {
  const auto center=Castles[i];
  assert(Elevation(center)==CastleZ[i]);
  for(double bank:{-1.,1.})
  {
   // Verify a clear swimming line, away from the central bridge pier,
   // and a walkable grade from the pool floor to either bank.
   const auto run=i?Point{0,-1}:Point{-1,0};
   const auto across=Point{-run.y*bank,run.x*bank};
   const auto under=shift(center,run,7550.);
   assert(SwimLevel(under)>ground(under).height+175.);
   for(int k=12;k<=40;++k)
   {
    const auto sample=ground(shift(under,across,k*200.));
    assert(sample.grade<1.1);
   }
   assert(ground(shift(under,across,8000.)).height>SwimLevel(under));
  }
  for(double d:{5450.,10550.})
   assert(std::abs(ground(shift(center,i?Point{0,-1}:Point{-1,0},d)).height-CastleZ[i])<12.);
 }
 assert(Span(FromBuild51({860000.,860000.}),Towns[1].center)<.01);
 assert(Span(FromBuild51({800000.,981000.}),Isles[0].center)<.01);
 assert(Span(FromBuild51({0.,-933200.}),PortEnd(Ports[2]))<.01);
}

void dock(Point end,Point out,double length)
{
 // The dock must meet land without a step larger than the hero can climb.
 assert(ground(shift(end,out,-length)).height>=Deck-45.);
 const auto landing=shift(end,out,-210.);
 assert(ground(landing).height<=Deck && CoastDistance(landing)>=-12000.);
 constexpr double berth=1050.;
 const auto ship=shift(end,out,berth);
 assert(Inside(ship,1450.) && Span(ship,landing)<1375.);
 // The sailing code probes 8.5 m ahead or astern. Check the actual hull
 // envelope too, including the shallower water along the pier.
 for(double side:{-850.,850.}) assert(Elevation(shift(ship,out,side))<=Sea-125.);
 for(double x=-950.;x<=950.;x+=25.)
 {
  const double keel=Sea-20.-215.*std::sqrt(1.-(x*x)/(950.*950.));
  const auto p=shift(ship,out,x);
  assert(Elevation(p)<keel && ground(p).height<keel);
 }
 for(double d=0.;d<=10000.;d+=100.)
 {
  const auto p=shift(ship,out,d);
  assert(Inside(p,1450.) && Elevation(p)<Sea-235.);
 }
}

void legacyIsland(const Isle& island,Point out)
{
 // Interior saves rotate and scale between the centre and foot of the
 // pier. Saves on the actual decking keep the same distance from shore.
 const auto c=island.oldCenter;
 const double len=Span(c,{});
 const Point radial{c.x/len,c.y/len};
 const auto moved=[&](double d,double across)
 {
  const auto old=shift(shift(c,radial,d),{-radial.y,radial.x},across);
  const auto p=LegacyPosition(old);
  assert(Span(LegacyPosition(p),p)<.001);
  return p;
 };
 for(double t:{0.,.25,.75,1.})
 {
  const auto expected=shift(island.center,out,t*(island.radius-IslandPier));
  assert(Span(moved(t*(island.oldRadius-IslandPier),0.),expected)<.001);
 }
 for(double d:{-IslandPier,-1600.,-210.,0.,1050.})
 {
  const auto expected=shift(island.center,out,island.radius+d);
  for(double offset:{-165.,0.,165.})
  {
   const auto p=moved(island.oldRadius+d,offset);
   assert(Span(p,shift(expected,{-out.y,out.x},offset))<.001);
  }
 }
}

void sailing()
{
 dock(NorthDock,{1.,0.},MainlandPier);
 for(const auto& port:Ports) dock(PortEnd(port),{0.,double(port.side)},PortPier);
 double maxIslandGrade=0.;
 for(const auto& island:Isles)
 {
  const auto c=island.center;
  const int side=c.y>0.?1:-1;
  const Point out{0.,double(side)};
  assert(c.x>LandSouth && c.x<LandNorth && ground(c).height>Sea);
  assert(side*(c.y-ShoreY(c.x,side))-island.radius>16000.);
  dock(shift(c,out,island.radius),out,IslandPier);
  for(double d=0.;d<=island.radius-210.;d+=25.)
   for(double x:{-170.,0.,170.})
   {
    const auto land=ground(shift({c.x+x,c.y},out,d));
    if(d>=island.radius-IslandPier && land.height<=Deck) continue;
    assert(land.height>Sea);
    maxIslandGrade=std::max(maxIslandGrade,land.grade);
   }
  legacyIsland(island,out);
 }
 const double angle=std::atan(maxIslandGrade)*180./std::acos(-1.);
 std::cout<<"Steepest island approach: "<<angle<<" degrees\n";
 assert(angle<48.);
 for(double x:{57000.,65790.,66000.})
  assert(Span(LegacyPosition({x,100.}),{LandNorth+x-66000.,100.})<.001);
 for(Point p:{Point{},Point{64000.,300.},Point{-30000.,-1200.}})
  assert(Span(p,LegacyPosition(p))==0.);
 for(double side:{-1.,1.})
  for(int i=0;i<720;++i)
  {
   const double t=i*std::acos(-1.)/360.;
   const Point p{PatrolLatitude(side>0.?0:1)+5200.*std::cos(t),-36000.+13000.*std::sin(t)};
   assert(Inside(p,1450.) && Elevation(p)<Sea-247.);
  }
 std::cout<<"Five mainland piers, seven island berths, both patrols and legacy positions passed\n";
}
}

int main()
{
 distances();
 flats();
 coastline();
 roads();
 rivers();
 sailing();
}
