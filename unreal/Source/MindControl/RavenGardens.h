#pragma once
#include "RavenStreets.h"
#include <cstdint>

namespace RavenPlan
{
struct Planting { Point foot; int species; double scale,yaw,radius; };
inline constexpr double Crown[]={456.,333.,239.,232.,425.,127.,140.,113.,86.};
inline constexpr int TreeKinds=5;
inline constexpr int Species=9;
// Replace only the visible crowns in this corridor. Reuse tree centres,
// collision, harvest IDs and the clearance reserved for each original crown.
inline bool RiverOak(const Planting& tree)
{
 return tree.species<TreeKinds && InChannel(tree.foot,1850.);
}
inline bool BesideWall(Point p,double r)
{
 for(int side:{0,1})
 {
  const auto& wall=side?EastWall:WestWall;
  int i=0;
  for(Point a:wall)
  {
   if(Dist2(a,p)<Sq(350.+r)) return true;
   if(i && (side || i-1!=Quay) && Segment2(p,wall[i-1],a)<Sq(100.+r)) return true;
   ++i;
  }
 }
 return false;
}
inline bool GardenSite(Point p,double r,const std::vector<Plot>& plots,const std::vector<Lane>& roads)
{
 if(std::abs(p.y)<480.+r || p.x>-5700. || Dist2(p,Market)<Sq(2120.+r) ||
    (p.x<-35000. && p.y<-4600.) || Harbor2(p)<1.42 || InChannel(p,715.+r*.4) ||
    (OnBridge(p,380.+r) && InChannel(p,1050.+r)) || Dist2(p,Falls)<Sq(1320.+r) ||
    (p.x<-38300. && p.y>3000. && p.y<7900.) ||
    (p.x>-11200. && p.x<-5800. && std::abs(p.y)<2350.+r) ||
    (p.x<-25300. && p.x>-27100. && p.y>-2400. && p.y<-1550.) || BesideWall(p,r*.78)) return false;
 for(auto box:plots) if(Contains(box,p,r+55.)) return false;
 for(auto lane:roads) if(Segment2(p,lane.a,lane.b)<Sq(lane.width*.5+60.+r*.65)) return false;
 return true;
}

// Independent seed keeps all existing garden, herb and quest sites stable.
// The taller reed clumps grow in the shallows and leave gaps for landings.
template<class Emit>
inline void CanalGrass(const std::vector<Plot>& plots,const std::vector<Lane>& roads,Emit emit)
{
 std::uint32_t state=193544u;
 const auto roll=[&](){state=state*1664525u+1013904223u; return double(state>>8)/16777216.;};
 for(double side:{-1.,1.})
 {
  for(double start=-8050.;start<10200.;start+=285.+roll()*340.)
  {
   const int count=3+int(roll()*5.);
   for(int i=0;i<count;++i)
   {
    const double y=start+47.*i+roll()*18.;
    const double x=Canal(y);
    const Point meadow{x+side*(747.+roll()*105.),y};
    if(OnBridge(meadow,485.) || std::abs(y+1280.)<180. || Harbor2(meadow)<1.28) continue;
    const double meadowScale=.8+roll()*.47;
    if(GardenSite(meadow,56.,plots,roads)) emit(meadow,false,meadowScale,360.*roll());
    if(i>2 || roll()<.26) continue;
    const Point sedge{x+side*(562.+roll()*32.),y};
    const double sedgeScale=.68+roll()*.48;
    if(!BesideWall(sedge,50.) && Harbor2(sedge)>1.28) emit(sedge,true,sedgeScale,360.*roll());
   }
  }
 }
}
// River willows, orchard pockets, mixed woodland beyond the ramparts, low drifts at the edges.
inline std::vector<Planting> Gardens(const std::vector<Plot>& plots,const std::vector<Lane>& roads)
{
 std::uint32_t state=72879;
 const auto roll=[&](){state=state*1664525u+1013904223u; return double(state>>8)/16777216.;};
 std::vector<Planting> result;
 result.reserve(1500);
 const auto sow=[&](Point p,int kind,double scale)
 {
  const double r=Crown[kind]*scale;
  if(std::abs(p.y)>12500. || p.x<-40400. || !GardenSite(p,r,plots,roads)) return;
  for(const auto& other:result)
  {
   const double spacing=(kind<TreeKinds)==(other.species<TreeKinds)?.84:.53;
   if(Dist2(p,other.foot)<Sq((r+other.radius)*spacing)) return;
  }
  result.push_back({p,kind,scale,360.*roll(),r});
 };
 for(double y=-9400.;y<10600.;y+=630.)
 {
  const double bank=roll()<.5?-1.:1.;
  const double scale=.78+roll()*.32;
  sow({Canal(y)+bank*(900.+roll()*220.),y},4,scale);
 }
 for(int k=0;k<4400 && result.size()<410;++k)
 {
  const Point p{-40200.+roll()*34300.,roll()*24800.-12400.};
  const bool rim=p.y<SideAt(WestWall,p.x) || p.y>SideAt(EastWall,p.x);
  const int kind=rim && roll()<.46?3:int(roll()*4.);
  sow(p,kind,(rim?.88:.68)+roll()*.42);
 }
 const auto trees=result.size();
 for(int k=0;k<5000 && result.size()<trees+980;++k)
 {
  const Point p{-40200.+roll()*34300.,roll()*24800.-12400.};
  const int kind=5+int(roll()*4.);
  const double angle=6.283185307*roll();
  for(int n=0;n<3 && result.size()<trees+980;++n)
  {
   const Point at{p.x+n*172.*std::cos(angle),p.y+n*172.*std::sin(angle)};
   const int variant=n==2 && roll()<.35?8:kind;
   sow(at,variant,.64+.48*roll());
  }
 }
 return result;
}
}
