#pragma once
#include "FrontierPlan.h"
#include <array>

namespace Frontier::Country
{
// All distances are in world centimetres. One holding and a few small
// stands per tile keep the mobile landscape bounded even along long roads.
enum class Kind { Empty, Field, Windmill, Abbey, Homestead, Pines, Heath, Tor };
// Keep the one ruined abbey on the western approach to the original valley.
// The other small roadside plots use completed one-, two- and three-storey homes.
inline constexpr int CottageStyle(int ix,int iy)
{
 return int(((std::uint32_t(ix)*747796405u)^(std::uint32_t(iy)*2891336453u))%3u);
}
struct Site
{
 Kind kind=Kind::Empty;
 Point at{};
 double yaw=0.;
 double radius() const
 {
  switch(kind)
  {
   case Kind::Field: case Kind::Windmill: return 2180.;
   case Kind::Abbey: case Kind::Homestead: return 1470.;
   case Kind::Pines: return 1530.;
   case Kind::Heath: return 620.;
   case Kind::Tor: return 520.;
   default:return 0.;
  }
 }
};

inline bool Open(Point p,double radius)
{
 return TownRange(p)>TownRadius+500.+radius && CoastDistance(p)<-5200.-radius &&
        CastleRange(p)>13000.+radius && ChannelDistance(p)>WaterWidth(p)+2200.+radius &&
        Span(p,CapeLight())>2200.+radius && Mountains(p)<.52 && Elevation(p)>Sea+480.;
}

// Use the actual diagonal of the streamed terrain for close planting and
// fence footings. The rendering path supplies the tile's saved vertex buffer.
template<class Sample>
inline double Floor(double x,double y,Sample sample)
{
 const int u=int(x/Step),v=int(y/Step);
 const double a=x/Step-u,b=y/Step-v;
 const int i=u+v*(Cells+1);
 return a+b<=1.?sample(i)*(1.-a-b)+sample(i+1)*a+sample(i+Cells+1)*b:
         sample(i+Cells+2)*(a+b-1.)+sample(i+Cells+1)*(1.-a)+sample(i+1)*(1.-b);
}

struct Plan
{
 Site holding;
 std::array<Site,5> verge{};
 int used=0;

 bool Reserve(Point p) const
 {
  // Include the existing canopy and its companion bush in the margin.
  if(holding.kind!=Kind::Empty && Span(holding.at,p)<holding.radius()+680.) return true;
  for(int i=0;i<used;++i)
   if(Span(verge[i].at,p)<verge[i].radius()+390.) return true;
  return false;
 }

 Plan(int ix,int iy)
 {
  if(Central(ix,iy)) return;
  // Isolate this stream from harvest IDs and the canopy placement stream.
  std::uint32_t state=std::uint32_t(ix)*0xa2c2a1bdu+std::uint32_t(iy)*0x9e3779b9u+57u;
  const auto dice=[&]()
  {
   state=state*1664525u+1013904223u;
   return double(state>>8)/16777216.;
  };
  const Point base{double(ix)*Tile,double(iy)*Tile};
  const Point mid{base.x+Tile*.5,base.y+Tile*.5};
  // The road index caps distance at 190 m. Each quarter tile is
  // completely inside 91 m of its midpoint, so reject empty tiles early.
  bool nearby=false;
  for(double dx:{-.25,.25}) for(double dy:{-.25,.25})
   if(!nearby && TrailDistance({mid.x+dx*Tile,mid.y+dy*Tile})<17500.) nearby=true;
  if(!nearby) return;
  const bool plains=Span(mid,Towns[4].center)<468000. || Span(mid,Towns[5].center)<264000. ||
                    Span(mid,Towns[6].center)<239000. || Span(mid,Towns[3].center)<221000.;
  const bool parish=TownRange(mid)<113000.;
  // Cereal fields are most common along the Greenmarket–Saltmere road.
  // Between towns, scatter isolated homesteads among the heather.
  const double roll=dice();
  const bool farm=roll<(plains?.65:parish?.49:.13);
  const bool relics=Span(mid,Sheet(711.,641.))<107000. || Span(mid,Sheet(392.,749.))<132000. ||
                    Span(mid,Sheet(626.,1046.))<174000. || Span(mid,Sheet(1245.,858.))<132000.;
  const bool smallPlot=!farm && roll>(relics?.70:plains?.93:parish?.96:.88);
  const Kind feature=smallPlot?(ix==-2 && iy==-4?Kind::Abbey:Kind::Homestead):
                      dice()<(plains?.36:.28)?Kind::Windmill:Kind::Field;
  double best=1.e9;
  if(farm || smallPlot)
   for(int i=0;i<25;++i)
   {
    const double x=3050.+(i%5)*4875.+(dice()-.5)*620.;
    const double y=3050.+(i/5)*4875.+(dice()-.5)*620.;
    const Point p{base.x+x,base.y+y};
    const double d=TrailDistance(p);
    if(d<3700. || d>8200.) continue;
    const double score=d+2300.*dice();
    if(score>=best || !Open(p,Site{feature,p,0.}.radius())) continue;
    const double z=Elevation(p);
    bool gentle=true;
    for(Point delta: {Point{1800.,0.},Point{-1800.,0.},Point{0.,1800.},Point{0.,-1800.}})
    {
     const Point q{p.x+delta.x,p.y+delta.y};
     if(std::abs(Elevation(q)-z)>(feature==Kind::Abbey?278.:feature==Kind::Homestead?132.:173.) || !Open(q,550.)) gentle=false;
    }
    if(!gentle) continue;
    const double dx=TrailDistance({p.x-64.,p.y})-TrailDistance({p.x+64.,p.y});
    const double dy=TrailDistance({p.x,p.y-64.})-TrailDistance({p.x,p.y+64.});
    holding={feature,p,std::atan2(dy,dx)};
    best=score;
   }
  // Sample in a coprime order to avoid a bias to one end of the tile.
  const int start=int(dice()*121.);
  for(int i=0;i<121 && used<int(verge.size());++i)
  {
   const int j=(i*47+start)%121;
   const double x=2050.+(j%11)*2150.+(dice()-.5)*670.;
   const double y=2050.+(j/11)*2150.+(dice()-.5)*670.;
   const Point p{base.x+x,base.y+y};
   const double d=TrailDistance(p);
   if(d<1360. || d>4700.) continue;
   const bool pine=d>2440. && dice()<(.24+Woodland(p)*.36);
   const Kind kind=pine?Kind::Pines:dice()<.62?Kind::Heath:Kind::Tor;
   const Site site{kind,p,dice()*6.283185307179586};
   if(d<site.radius()+690. || !Open(p,site.radius())) continue;
   if(holding.kind!=Kind::Empty && Span(p,holding.at)<holding.radius()+site.radius()+300.) continue;
   bool free=true;
   for(int k=0;k<used;++k)
    if(Span(p,verge[k].at)<site.radius()+verge[k].radius()+530.) free=false;
   if(free) verge[used++]=site;
  }
 }
};
}
