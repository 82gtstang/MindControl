#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// The reference is north up. Anchor the original campaign on the illustrated
// market. Use the same chart coordinates for terrain, travel and the HUD.
namespace Frontier
{
struct Point {double x,y;};
struct Town {const char* name; Point center;};
inline constexpr double ScaleCM=3700., TownRadius=16000., TownZ=260., Sea=-550.;
inline constexpr Point Sheet(double east,double down)
{
 return {(571.-down)*ScaleCM,(east-900.)*ScaleCM};
}
inline constexpr double MinX=Sheet(0,1310).x,MaxX=Sheet(0,190).x;
inline constexpr double MinY=Sheet(-75,0).y,MaxY=Sheet(1475,0).y;
inline constexpr double LandNorth=Sheet(0,247).x,LandSouth=Sheet(0,1242).x;
inline constexpr int Cells=64, Step=400, Tile=Cells*Step, CoreTiles=3;
inline constexpr double Core=CoreTiles*Tile;
inline constexpr int Count=8;
inline constexpr Town Towns[Count]={
 {"Stonebrook",Sheet(612,395)},{"Cliffhaven",Sheet(1222,453)},
 {"Rivermere",Sheet(1200,707)},{"Oakridge",Sheet(856,999)},
 {"Greenmarket",Sheet(677,832)},{"Saltmere",Sheet(273,1032)},
 {"Lakeford",Sheet(297,686)},{"Northwind",Sheet(135,454)}
};
inline constexpr Point Castles[]={Sheet(135,425),Sheet(1263,964)};
inline constexpr double CastleZ[]={6200.,7400.};
inline constexpr bool Central(int x,int y)
{
 return x>=-CoreTiles && x<CoreTiles && y>=-CoreTiles && y<CoreTiles;
}
inline bool Inside(Point p,double margin=0.)
{
 return p.x>=MinX+margin && p.x<=MaxX-margin && p.y>=MinY+margin && p.y<=MaxY-margin;
}
inline double Extent(Point p){return std::max(std::abs(p.x),std::abs(p.y));}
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
inline double Mix(double a,double b,double t){return a+(b-a)*t;}
inline Point Between(Point a,Point b,double t){return {Mix(a.x,b.x,t),Mix(a.y,b.y,t)};}
inline double TownRange(Point p)
{
 double d=1.e16;
 for(const auto& town:Towns)
 {
  const double x=town.center.x-p.x,y=town.center.y-p.y;
  d=std::min(d,x*x+y*y);
 }
 return std::sqrt(d);
}
inline double CastleRange(Point p){return std::min(Span(Castles[0],p),Span(Castles[1],p));}
inline bool InMarket(double x,double y){return TownRange({x,y})<5000.;}
struct Port {int town,side;};
inline constexpr Port Ports[]={{1,1},{5,-1},{6,-1},{2,1}};
struct Sounding {double down,west,east,river;};
// Draw the profile through the headlands, the two western bays, the cliff
// port and the falls at Sunderfall. Smooth interpolation keeps docks level.
inline constexpr Sounding Coast[]={
 {247,295,1190,1066},{315,136,1320,1030},{376,38,1360,1096},
 {423,11,1331,1060},{453,12,1309,1105},{496,39,1260,1090},
 {548,66,1289,1143},{590,35,1371,1114},{624,113,1394,1057},
 {655,196,1350,1012},{686,229,1316,995},{707,222,1290,981},
 {739,248,1344,957},{780,121,1409,932},{823,9,1368,990},
 {854,208,1330,1089},{896,268,1386,1165},{946,172,1401,1140},
 {976,193,1390,1124},{1032,204,1375,1114},{1080,320,1357,1112},
 {1126,470,1355,1089},{1160,434,1349,1120},{1195,373,1274,1140},
 {1242,344,1220,1154}
};
inline double ChartValue(double x,int channel)
{
 const double y=571.-x/ScaleCM;
 constexpr int last=int(sizeof(Coast)/sizeof(Coast[0]))-1;
 int i=0,j=last;
 while(i+1<j)
 {
  const int m=(i+j)/2;
  if(Coast[m].down<=y) i=m; else j=m;
 }
 const auto value=[channel](const Sounding& s){return channel<0?s.west:channel>0?s.east:s.river;};
 return Sheet(Mix(value(Coast[i]),value(Coast[j]),Smooth(Coast[i].down,Coast[j].down,y)),0).y;
}
inline double ShoreY(double x,int side)
{
 double fade=1.;
 for(const auto port:Ports)
  if(port.side==side) fade=std::min(fade,Smooth(4200.,24500.,std::abs(x-Towns[port.town].center.x)));
 const double ripple=4160.*std::sin(x/18300.+side)+2100.*std::cos(x/8350.)+630.*std::sin(x/2210.);
 return ChartValue(x,side)+fade*ripple;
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
inline double CoastDistance(Point p)
{
 const int side=p.y<0.?-1:1;
 return std::max({p.x-LandNorth,LandSouth-p.x,side*(p.y-ShoreY(p.x,side))});
}
inline constexpr Point NorthDock{LandNorth,0.};
inline constexpr double PatrolLatitude(int i){return i==0?LandNorth+28000.:LandSouth-28000.;}

struct Road {Point a,b; Point bend[3];};
inline constexpr Road Route(int a,int b,Point one,Point two,Point three)
{
 return {a<0?Point{}:Towns[a].center,b<0?Point{}:Towns[b].center,{one,two,three}};
}
inline Road Direct(Point a,Point b){return {a,b,{Between(a,b,.25),Between(a,b,.5),Between(a,b,.75)}};}
inline const Road Roads[]={
 Route(-1,0,Sheet(785,539),Sheet(710,503),Sheet(740,428)),
 Route(-1,1,Sheet(970,505),Sheet(1040,512),Sheet(1143,466)),
 Route(-1,2,Sheet(974,614),Sheet(1050,631),Sheet(1132,683)),
 Route(-1,4,Sheet(796,628),Sheet(701,710),Sheet(634,763)),
 Route(0,7,Sheet(529,447),Sheet(418,480),Sheet(250,464)),
 Route(0,6,Sheet(553,455),Sheet(510,546),Sheet(386,622)),
 Route(7,6,Sheet(202,509),Sheet(317,560),Sheet(360,620)),
 Route(6,4,Sheet(411,694),Sheet(532,729),Sheet(611,751)),
 Route(6,5,Sheet(415,751),Sheet(387,842),Sheet(345,938)),
 Route(4,5,Sheet(564,886),Sheet(446,907),Sheet(391,997)),
 Route(4,3,Sheet(694,887),Sheet(738,953),Sheet(794,958)),
 Route(5,3,Sheet(431,1042),Sheet(595,1101),Sheet(748,1083)),
 Route(4,2,Sheet(818,805),Sheet(932,779),Sheet(1097,766)),
 Route(1,2,Sheet(1186,532),Sheet(1231,607),Sheet(1192,649)),
 Route(2,3,Sheet(1108,753),Sheet(1028,848),Sheet(935,940)),
 {Towns[3].center,Castles[1],{Sheet(992,1024),Sheet(1068,987),Sheet(1174,964)}},
 Direct(Towns[7].center,Castles[0]),
 {Towns[0].center,NorthDock,{Sheet(713,364),Sheet(838,336),Sheet(900,281)}},
 Direct(Towns[1].center,PortEnd(Ports[0])),Direct(Towns[5].center,PortEnd(Ports[1])),
 Direct(Towns[6].center,PortEnd(Ports[2])),Direct(Towns[2].center,PortEnd(Ports[3]))
};
inline constexpr int RoadCount=int(sizeof(Roads)/sizeof(Roads[0]));
inline Point Approach(Point a,Point b)
{
 const double k=std::round(std::atan2(b.y-a.y,b.x-a.x)/.7853981633974483)*.7853981633974483;
 return {a.x+20500.*std::cos(k),a.y+20500.*std::sin(k)};
}
// Run straight through the gate, then bend onto the old trade route.
inline Point AlongRoad(int index,double t)
{
 const Road& road=Roads[index];
 if(index==16 || index>=18) return Between(road.a,road.b,t);
 const Point nodes[]={road.a,Approach(road.a,road.bend[0]),road.bend[0],road.bend[1],
                      road.bend[2],Approach(road.b,road.bend[2]),road.b};
 const double step=std::clamp(t,0.,1.)*6.;
 const int i=std::min(int(step),5);
 const double u=step-i;
 if(i==0 || i==5) return Between(nodes[i],nodes[i+1],u);
 const auto cubic=[&](double a,double b,double c,double d)
 {
  const double start=i==1?b-a:(c-a)*.5;
  const double end=i==4?d-c:(d-b)*.5;
  return Mix(b,c,u*u*(3.-2.*u))+u*(1.-u)*((1.-u)*start-u*end);
 };
 return {cubic(nodes[i-1].x,nodes[i].x,nodes[i+1].x,nodes[i+2].x),
         cubic(nodes[i-1].y,nodes[i].y,nodes[i+1].y,nodes[i+2].y)};
}
// Index only the segments influencing a terrain cell. Queries are read-only
// after initialization so HUD sampling and game streaming can run together.
struct FRoadAtlas
{
 struct Segment {Point a; double dx,dy,inverse;};
 static constexpr int Side=51200,Rows=84,Columns=115;
 static constexpr int Samples=192;
 std::vector<std::vector<Segment>> bins;
 static int Row(double x){return std::clamp(int((x-MinX)/Side),0,Rows-1);}
 static int Col(double y){return std::clamp(int((y-MinY)/Side),0,Columns-1);}
 FRoadAtlas():bins(Rows*Columns)
 {
  for(int i=0;i<RoadCount;++i)
  {
   Point a=Roads[i].a;
   for(int k=1;k<=Samples;++k)
   {
    const auto b=AlongRoad(i,double(k)/Samples);
    const double dx=b.x-a.x,dy=b.y-a.y;
    const Segment segment{a,dx,dy,1./std::max(1.,dx*dx+dy*dy)};
    constexpr double reach=19000.;
    for(int row=Row(std::min(a.x,b.x)-reach);row<=Row(std::max(a.x,b.x)+reach);++row)
     for(int col=Col(std::min(a.y,b.y)-reach);col<=Col(std::max(a.y,b.y)+reach);++col)
      bins[row*Columns+col].push_back(segment);
    a=b;
   }
  }
 }
 double Gap(Point p) const
 {
  double result=19000.*19000.;
  for(const auto& s:bins[Row(p.x)*Columns+Col(p.y)])
  {
   const double x=p.x-s.a.x,y=p.y-s.a.y;
   const double t=std::clamp((x*s.dx+y*s.dy)*s.inverse,0.,1.);
   const double dx=x-t*s.dx,dy=y-t*s.dy;
   result=std::min(result,dx*dx+dy*dy);
  }
  return std::sqrt(result);
 }
};
inline double TrailDistance(Point p)
{
 static const FRoadAtlas routes;
 return routes.Gap(p);
}
inline double TrailCoverage(Point p)
{
 const double extent=Extent(p);
 const double width=1.+.6*(1.-Smooth(52000.,Core,extent));
 return Smooth(11000.,16000.,extent)*(1.-Smooth(300.*width,625.*width,TrailDistance(p)));
}
inline double Woodland(Point p)
{
 return Smooth(-.42,.55,std::sin(p.x/2850.+p.y/5200.)*std::cos(p.y/3400.-p.x/6900.));
}
// River stations are measured along the same north/south axis as the chart.
// Use the perpendicular distance even where the channel turns sharply.
inline double RiverY(double x)
{
 return ChartValue(x,0)+3190.*std::sin(x/17600.)+920.*std::cos(x/5700.);
}
inline Point RiverAt(double t)
{
 const double x=Mix(LandNorth,LandSouth,t);
 return {x,RiverY(x)};
}
inline double RiverOffset(Point p)
{
 const double lateral=p.y-RiverY(p.x);
 if(std::abs(lateral)>830000.) return lateral;
 const double gradient=(RiverY(p.x+100.)-RiverY(p.x-100.))/200.;
 return lateral/std::sqrt(1.+gradient*gradient);
}
inline double RiverDistance(Point p)
{
 return std::max({std::abs(RiverOffset(p)),p.x-LandNorth,LandSouth-p.x});
}
struct Crossing {Point center,axis;};
inline const std::vector<Crossing>& RiverBridges()
{
 static const auto crossings=[]()
 {
  std::vector<Crossing> list;
  for(int i=0;i<RoadCount;++i)
  {
   const auto side=[i](double t)
   {
    const auto p=AlongRoad(i,t);
    return p.y-RiverY(p.x);
   };
   bool last=side(0.)<0.;
   for(int k=1;k<=FRoadAtlas::Samples;++k)
   {
    double lo=double(k-1)/FRoadAtlas::Samples,hi=double(k)/FRoadAtlas::Samples;
    if((side(hi)<0.)==last) continue;
    for(int it=0;it<36;++it)
    {
     const double mid=(lo+hi)*.5;
     if((side(mid)<0.)==last) lo=mid; else hi=mid;
    }
    const Point a=AlongRoad(i,lo-.0001),b=AlongRoad(i,lo+.0001);
    const double length=Span(a,b);
    list.push_back({AlongRoad(i,lo),{(b.x-a.x)/length,(b.y-a.y)/length}});
    last=!last;
   }
  }
  return list;
 }();
 return crossings;
}
inline const std::vector<Point>& Crossings()
{
 static const auto points=[]()
 {
  std::vector<Point> result;
  for(const auto& bridge:RiverBridges()) result.push_back(bridge.center);
  return result;
 }();
 return points;
}
struct Isle {Point oldCenter,center; double radius,oldRadius;};
// Keep island identity and old coordinates for saves. Two stacks off
// Cliffhaven, three by Lakeford, and the beacon pair below Saltmere.
inline constexpr Isle Isles[]={
 {{85000,21000},Sheet(1366,472),7100,5600},{{42000,82000},Sheet(1358,543),5850,6500},
 {{-14000,86500},Sheet(102,660),8400,5500},{{-82000,47000},Sheet(78,709),9900,6900},
 {{-87500,-21500},Sheet(121,855),6900,4800},{{-38000,-83500},Sheet(232,1153),9300,5800},
 {{50000,-81500},Sheet(199,1209),6700,6900}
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
 if(p.x>=57000. && p.x<=66250. && std::abs(p.y)<260.) p.x+=LandNorth-66000.;
 return p;
}
inline double Shore(double inland,double d)
{
 // The walking surface meets the dock, then falls below the ship keel.
 const double shelf=Mix(inland,Sea+85.,Smooth(-2600.,-1250.,d));
 return Mix(shelf,Sea-3840.,Smooth(-985.,6950.,d));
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
inline double Mountains(Point p)
{
 const double peaks=ReliefField(p,61000.)+.38*ReliefField(p,20400.);
 const double north=Smooth(Sheet(0,421).x,Sheet(0,279).x,p.x+peaks*115000.);
 const double highlands=1.-Smooth(48000.,183000.,std::abs(p.x-Sheet(0,548).x-.14*(p.y-Sheet(540,0).y)+peaks*48000.));
 const double west=highlands*Smooth(550000.,1320000.,-p.y);
 return std::max(north,west)*(.61+.39*Smooth(-.68,.64,peaks));
}
// The long river drops in shelves. Bridge sites sit on the quiet reaches.
inline constexpr double FallsX[]={Sheet(0,356).x,Sheet(0,570).x,Sheet(0,682).x,
 Sheet(0,885).x,Sheet(0,1096).x,Sheet(0,1180).x,Sheet(0,1236).x};
inline constexpr double SpringX=Sheet(0,303).x;
inline constexpr double FallRise[]={1840.,970.,1120.,1130.,1270.,960.,830.};
inline double RiverLevel(double x,double ramp=740.)
{
 double level=Sea;
 for(int i=0;i<7;++i) level+=FallRise[i]*Smooth(FallsX[i]-ramp,FallsX[i]+ramp,x);
 return level;
}
inline double ChannelDistance(Point p)
{
 if(p.x>SpringX) return Span(p,{SpringX,RiverY(SpringX)});
 return RiverDistance(p);
}
inline double WaterWidth(Point p)
{
 double width=935.+94.*std::sin(p.x/15400.)+63.*std::cos(p.x/6400.);
 // A glacial lake feeds the river at the foot of the northern ridge.
 width+=7250.*(1.-Smooth(0.,23100.,std::abs(p.x-SpringX)));
 return width;
}
inline double Snow(Point p,double z)
{
 return Smooth(10900.,15400.,z+ReliefField(p,5700.)*1540.);
}
inline double CastleCut(Point p,int i)
{
 const auto c=Castles[i];
 const double along=i?c.y-p.y:c.x-p.x;
 const double across=std::abs(i?c.x-p.x:c.y-p.y);
 return Smooth(6000.,7000.,along)*(1.-Smooth(9000.,10000.,along))*(1.-Smooth(3400.,9850.,across));
}
// Shallow exits at either end of the pool below each castle bridge.
inline double SwimLevel(Point p)
{
 for(int i=0;i<2;++i)
  if(Span(p,Castles[i])<12000. && CastleCut(p,i)>.65) return CastleZ[i]-2420.;
 return p.y>0. && ChannelDistance(p)<WaterWidth(p)+450.?RiverLevel(p.x):Sea;
}
inline double Elevation(Point p)
{
 const double edge=Extent(p);
 if(edge<=Core) return TownZ;
 const double d=CoastDistance(p);
 if(d>7000.)
 {
  for(const auto& island:Isles)
   if(std::abs(p.x-island.center.x)<21000. && std::abs(p.y-island.center.y)<21000.)
    return IslandHeight(p,island);
  return Sea-3840.;
 }
 const double nearTown=TownRange(p);
 if(nearTown<=TownRadius+800.) return TownZ;
 const double path=TrailDistance(p);
 const double a=ReliefField(p,83800.),b=ReliefField({p.y,-p.x},37800.);
 const double ripple=ReliefField(p,9600.);
 const double hills=980.+570.*a+510.*b+265.*a*b+185.*ripple;
 const double ridge=Smooth(.34,1.,.5+.26*a-.24*b)*Smooth(1800.,16500.,path);
 const double relief=hills+ridge*(2240.+440.*ReliefField(p,17200.));
 const double mountain=Mountains(p);
 // Ease the passes through the peaks, with snowy ridges on either side.
 const double pass=Smooth(2250.,18500.,path);
 const double summit=mountain*(.46+.54*pass)*(16600.+4290.*ReliefField(p,42100.)+1280.*ripple);
 const double cliff=Smooth(-104000.,-14700.,d)*(.63+.37*b)*Smooth(1250.,17000.,path);
 double land=relief+summit+4850.*cliff;
 // Long graded embankments on the upper river. The stone bridges are
 // 64 m long, with both ends seated on the same level bank shelf.
 if(p.y>0. && p.x<SpringX+184000.)
 {
  const double river=ChannelDistance(p),width=WaterWidth(p);
  const double influence=1.-Smooth(width+2450.,width+104000.,river);
  if(influence>0.)
  {
   const double ramp=740.+12000.*Smooth(width+700.,width+23600.,river);
   const double shelf=RiverLevel(p.x,ramp);
   const double bench=shelf-245.+470.*Smooth(width-725.,width+725.,river);
   land=Mix(land,bench,influence);
  }
 }
 for(int i=0;i<2;++i)
 {
  const double dist=Span(p,Castles[i]);
  const double approach=Smooth(11700.,35800.,dist);
  if(approach<1.) land=Mix(CastleZ[i]-2800.*CastleCut(p,i),land,approach);
 }
 const double blend=Smooth(Core,Core+42000.,edge)*Smooth(TownRadius+800.,TownRadius+70400.,nearTown);
 land=Mix(TownZ,land,blend);
 if(d<-85000.) return land;
 double coast=Shore(Mix(land,Sea+225.,Smooth(-85000.,-3000.,d)),d);
 // Keep the last cascade and the channel to open sea below the water.
 if(p.x<LandSouth+85000. && p.y>0.)
  coast=std::min(coast,Mix(land,coast,Smooth(1000.,3000.,ChannelDistance(p))));
 return Mix(Sea+710.,coast,Smooth(1150.,3250.,Span(p,CapeLight())));
}

// Preserve local offsets in every moved settlement, island and original
// port. Recover wilderness saves landing offshore at their nearest town.
inline Point FromBuild51(Point p)
{
 constexpr Point towns[]={{860000,0},{860000,860000},{0,860000},{-860000,860000},
                          {-860000,0},{-860000,-860000},{0,-860000},{860000,-860000}};
 constexpr Point isles[]={{800000,981000},{719000,1055000},{128000,-1056000},{32000,-987000},
                          {-233000,-1123000},{-929000,-1016000},{-1040000,-1105000}};
 constexpr Point docks[]={{860000,927200},{-860000,-929200},{0,-933200},{1075200,0}};
 const auto move=[p](Point from,Point to){return Point{p.x-from.x+to.x,p.y-from.y+to.y};};
 for(int i=0;i<7;++i)
  if(Span(p,isles[i])<=Isles[i].radius+1800.) return move(isles[i],Isles[i].center);
 for(int i=0;i<4;++i)
  if(Span(p,docks[i])<=10300.) return move(docks[i],i==3?NorthDock:PortEnd(Ports[i]));
 int choice=0;
 for(int i=0;i<Count;++i)
 {
  if(Span(p,towns[i])<TownRadius+1000.) return move(towns[i],Towns[i].center);
  if(Span(p,towns[i])<Span(p,towns[choice])) choice=i;
 }
 if(CoastDistance(p)>-2500. || ChannelDistance(p)<WaterWidth(p)+800.)
  return {Towns[choice].center.x-3400.,Towns[choice].center.y};
 return p;
}
}
