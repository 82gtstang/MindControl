#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Shared by the world generator, chart and native route tests. Coordinates
// are centimetres, +X north, +Y east. One normal full-stick second is 5.2 m.
namespace Frontier
{
struct Point { double x,y; };
struct Town { const char* name; Point center; };
struct Road { Point a,b; };
inline constexpr double Spacing=860000., TownRadius=16000., TownZ=260.;
inline constexpr int Count=8;
inline constexpr Town Towns[Count]={
 {"Stonebrook",{Spacing,0}},{"Cliffhaven",{Spacing,Spacing}},
 {"Rivermere",{0,Spacing}},{"Oakridge",{-Spacing,Spacing}},
 {"Greenmarket",{-Spacing,0}},{"Saltmere",{-Spacing,-Spacing}},
 {"Lakeford",{0,-Spacing}},{"Northwind",{Spacing,-Spacing}}
};
inline constexpr int RoadCount=2*Count;
inline constexpr Road Roads[RoadCount]={
 {{},Towns[0].center},{{},Towns[1].center},{{},Towns[2].center},{{},Towns[3].center},
 {{},Towns[4].center},{{},Towns[5].center},{{},Towns[6].center},{{},Towns[7].center},
 {Towns[0].center,Towns[1].center},{Towns[1].center,Towns[2].center},
 {Towns[2].center,Towns[3].center},{Towns[3].center,Towns[4].center},
 {Towns[4].center,Towns[5].center},{Towns[5].center,Towns[6].center},
 {Towns[6].center,Towns[7].center},{Towns[7].center,Towns[0].center}
};
inline constexpr int Cells=64, Step=400, Tile=Cells*Step, CoreTiles=3;
inline constexpr double Core=CoreTiles*Tile, MainlandHalf=42.*Tile, SeaLimit=52.*Tile, Sea=-550.;
inline constexpr double PatrolX=MainlandHalf+28000.;
inline constexpr bool Central(int x,int y)
{
 return x>=-CoreTiles && x<CoreTiles && y>=-CoreTiles && y<CoreTiles;
}
inline double Extent(Point p) { return std::max(std::abs(p.x),std::abs(p.y)); }
inline double Span(Point a,Point b)
{
 const double x=a.x-b.x,y=a.y-b.y;
 return std::sqrt(x*x+y*y);
}
inline double Smooth(double lo,double hi,double value)
{
 const double t=std::clamp((value-lo)/(hi-lo),0.,1.);
 return t*t*(3.-2.*t);
}
inline double Mix(double a,double b,double t) {return a+(b-a)*t;}
inline double TownRange(Point p)
{
 // The nearest of the eight centres is on the nearest side of the square.
 const double x=std::max(std::abs(p.x),std::abs(p.y)),y=std::min(std::abs(p.x),std::abs(p.y));
 return Span({x,y},{Spacing,y>Spacing*.5?Spacing:0.});
}
inline bool InMarket(double x,double y) {return TownRange({x,y})<5000.;}
// Eldenreach's western coves, southwestern headland and eastern cliffs.
// Keep the dock approaches perpendicular to the water. The atlas samples
// this same profile rather than using a rectangular land proxy.
struct Port {int town,side;};
inline constexpr Port Ports[]={{1,1},{5,-1},{6,-1}};
inline double ShoreY(double x,int side)
{
 const auto cove=[x](double at,double halfWidth)
 {
  return 1.-Smooth(7000.,halfWidth,std::abs(x-at));
 };
 const double west=MainlandHalf-142000.*cove(0.,293000.)-146000.*cove(-Spacing,276000.)
                   -54000.*cove(-385000.,166000.)-36000.*cove(480000.,225000.);
 const double east=MainlandHalf-148000.*cove(Spacing,292000.)-44000.*cove(122000.,311000.);
 const double rough=Smooth(5500.,27500.,std::min(std::abs(x),std::abs(std::abs(x)-Spacing)));
 const double edge=6400.*std::sin(x/18300.+side)+2780.*std::cos(x/8350.)+650.*std::sin(x/2210.);
 // Sweep the headlands inward beyond the ports. Leave room for the
 // southern beacon channel and a wider crown on the mountainous north.
 const double cape=Smooth(952000.,MainlandHalf,std::abs(x));
 const double taper=x<0.?(side<0?323000.:206000.):(side<0?162000.:245000.);
 return side*((side<0?west:east)+rough*edge-taper*cape);
}
inline Point PortEnd(Port port)
{
 const double x=Towns[port.town].center.x;
 return {x,ShoreY(x,port.side)};
}
inline Point CapeLight()
{
 const auto end=PortEnd(Ports[0]);
 return {end.x+3700.,end.y-6100.};
}
inline double TrailDistance(Point p)
{
 // Axes, diagonals and the four sides. The north road continues to the pier.
 const double x=std::max(std::abs(p.x),std::abs(p.y)),y=std::min(std::abs(p.x),std::abs(p.y));
 if(x>Spacing)
 {
  double gap=x-Spacing;
  if(p.x>Spacing && p.x<=MainlandHalf) gap=std::min(gap,std::abs(p.y));
  for(const auto& port:Ports)
   if(port.side*p.y>Spacing) gap=std::min(gap,std::abs(p.x-Towns[port.town].center.x));
  return gap;
 }
 return std::min({y,(x-y)*.7071067811865475,Spacing-x});
}
inline double TrailCoverage(Point p)
{
 const double extent=Extent(p);
 // Widen the approaches on the coarser historic grid.
 const double width=1.+.65*(1.-Smooth(52000.,Core,extent));
 return Smooth(11000.,16000.,extent)*(1.-Smooth(245.*width,550.*width,TrailDistance(p)));
}
inline double Woodland(Point p)
{
 return Smooth(-.42,.55,std::sin(p.x/2850.+p.y/5200.)*std::cos(p.y/3400.-p.x/6900.));
}

struct Isle {Point oldCenter,center; double radius,oldRadius;};
// Keep island identity and old coordinates for saves. Two stacks off
// Cliffhaven, three by Lakeford, and the beacon pair below Saltmere.
inline constexpr Isle Isles[]={
 {{85000,21000},{800000,981000},7100,5600},{{42000,82000},{719000,1055000},5850,6500},
 {{-14000,86500},{128000,-1056000},8400,5500},{{-82000,47000},{32000,-987000},9900,6900},
 {{-87500,-21500},{-233000,-1123000},6900,4800},{{-38000,-83500},{-929000,-1016000},9300,5800},
 {{50000,-81500},{-1040000,-1105000},6700,6900}
};
inline constexpr int BeaconIsle=5;
inline double Offshore(const Isle& island) {return island.center.y>0.?1.:-1.;}
inline Point LegacyPosition(Point p)
{
 for(const auto& island:Isles)
 {
  const Point c=island.oldCenter;
  const double d=Span(p,c);
  const double prior=island.oldRadius;
  if(d>prior+2000.) continue;
  const double k=Offshore(island)/Span(c,{});
  const double radial=((p.x-c.x)*c.x+(p.y-c.y)*c.y)*k;
  const double lateral=((p.x-c.x)*c.y-(p.y-c.y)*c.x)*k;
  if(std::abs(lateral)<=235. && radial*Offshore(island)>=prior-2800.-.01)
   return {island.center.x+lateral,island.center.y+radial+Offshore(island)*(island.radius-prior)};
  // Keep positions relative to the edge on a pier and proportional on land.
  const double scale=d>prior-2800.?(d+island.radius-prior)/d:(island.radius-2800.)/(prior-2800.);
  return {island.center.x+lateral*scale,island.center.y+radial*scale};
 }
 if(p.x>=57000. && p.x<=66250. && std::abs(p.y)<260.) p.x+=MainlandHalf-66000.;
 return p;
}
inline double CoastDistance(Point p)
{
 const int side=p.y<0.?-1:1;
 return std::max(std::abs(p.x)-MainlandHalf,side*(p.y-ShoreY(p.x,side)));
}
inline double Shore(double inland,double d)
{
 // The walking surface meets the dock, then falls below the ship keel.
 const double shelf=Mix(inland,Sea+85.,Smooth(-2600.,-1250.,d));
 return Mix(shelf,Sea-3840.,Smooth(-1000.,6950.,d));
}
inline double IslandHeight(Point p,const Isle& island)
{
 const double x=p.x-island.center.x,y=(p.y-island.center.y)*Offshore(island);
 const double r=island.radius;
 const double channel=Smooth(1250.,3600.,std::abs(x));
 const double phase=island.center.x*.00017;
 const double bend=std::sin(y/2450.+phase)*.20+std::cos((x+y)/1590.)*.105;
 const double d=std::sqrt(x*x+y*y)-r*(1.+channel*bend);
 double crown=Sea+780.+190.*std::sin(x/1170.+phase)*std::cos(y/1600.);
 if(&island==&Isles[BeaconIsle]) crown=Mix(Sea+960.,crown,Smooth(980.,2550.,Span({x,y},{})));
 crown+=channel*(560.+1420.*Smooth(-.6,1.,std::sin(x/1590.)*std::cos(y/1900.+phase)));
 double height=Shore(crown,d);
 // Low, separate sea stacks along the headlands. Keep an open shipping
 // lane from each jetty, with rougher cliffs on the two flanks.
 if(channel>0.)
  for(int i=0;i<5;++i)
  {
   const double a=phase+i*2.39996;
   const double sx=std::cos(a)*(r+3900.),sy=std::sin(a)*(r+3900.);
   if(std::abs(sx)<3800.) continue;
   const double dist=Span({x,y},{sx,sy});
   const double summit=Sea+510.+(i%3)*470.;
   height=std::max(height,Mix(summit,Sea-3840.,Smooth(250.,3300.+230.*i,dist)));
  }
 return height;
}
// Smooth multiscale relief avoids repeating rows of hills on long routes.
// Hash integer lattice points, so tile order and save/load cannot change it.
inline double ReliefField(Point p,double period)
{
 const double u=(p.x+.37*p.y)/period,v=(p.y-.37*p.x)/period;
 const int x=int(std::floor(u)),y=int(std::floor(v));
 const auto sample=[](int i,int j)
 {
  std::uint32_t h=std::uint32_t(i)*0x9E3779B1u+std::uint32_t(j)*0x85EBCA77u;
  h=(h^(h>>16))*0x7FEB352Du;
  h=(h^(h>>15))*0x846CA68Bu;
  return double((h^(h>>16))&65535u)/32767.5-1.;
 };
 const double fx=Smooth(0.,1.,u-x);
 return Mix(Mix(sample(x,y),sample(x+1,y),fx),Mix(sample(x,y+1),sample(x+1,y+1),fx),
            Smooth(0.,1.,v-y));
}
inline double Elevation(Point p)
{
 const double edge=Extent(p);
 if(edge>MainlandHalf+10000. || std::abs(p.y)>900000.)
 {
  for(const auto& island:Isles)
   if(std::abs(p.x-island.center.x)<21000. && std::abs(p.y-island.center.y)<21000.)
    return IslandHeight(p,island);
  if(CoastDistance(p)>7000.) return Sea-3840.;
 }
 if(edge<=Core) return TownZ;
 const double nearTown=TownRange(p);
 if(nearTown<=TownRadius+800.) return TownZ;
 const double a=ReliefField(p,83800.),b=ReliefField({p.y,-p.x},37800.);
 const double ripple=ReliefField(p,9600.);
 const double hills=980.+570.*a+510.*b+265.*a*b+185.*ripple;
 const double ridge=Smooth(.34,1.,.5+.26*a-.24*b)*Smooth(1800.,16500.,TrailDistance(p));
 const double relief=hills+ridge*(2240.+440.*ReliefField(p,17200.));
 const double blend=Smooth(Core,Core+18000.,edge)*Smooth(TownRadius+800.,TownRadius+22200.,nearTown);
 const double land=Mix(TownZ,relief,blend);
 if(std::abs(p.y)<890000. && std::abs(p.x)<952000.) return land;
 const double d=CoastDistance(p);
 const double coast=Shore(Mix(land,Sea+225.,Smooth(-25000.,-3000.,d)),d);
 const double light=Span(p,CapeLight());
 return Mix(Sea+710.,coast,Smooth(1150.,3250.,light));
}
}
