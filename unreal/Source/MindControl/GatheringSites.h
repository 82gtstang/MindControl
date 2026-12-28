#pragma once

#include "RavenGardens.h"
#include "Spellcraft.h"

// World centimetres. Stable IDs belong to planting sites, never to the order
// in which ray casts happen to succeed or to a mesh component's instance index.
namespace GatheringSites
{
 using RavenPlan::Point;
 inline constexpr Point Spiritwood{-42500,3600}, Fens{-41600,-7800}, Plains{-45100,-4000};
 struct Pool
 {
  Point center;
  double rx,ry,surface;
  Point at(double t,double r) const {return {center.x+rx*r*std::cos(t),center.y+ry*r*std::sin(t)};}
  double radius2(Point p) const
  {
   return RavenPlan::Sq((p.x-center.x)/rx)+RavenPlan::Sq((p.y-center.y)/ry);
  }
 };
 // Shallow wading pools. The outer bank is kept clear of the harbor,
 // city walls and approaches to Rimecatacombs.
 inline constexpr Pool Marsh[]={
  {Fens,540.,655.,396.}, {{-42600.,-6550.},425.,510.,402.}, {Plains,680.,515.,104.}
 };
 inline bool Wet(Point p)
 {
  for(const auto& pool:Marsh) if(pool.radius2(p)<1.08*1.08) return true;
  return false;
 }
 inline bool InRegion(Point p)
 {
  return RavenPlan::Dist2(p,Spiritwood)<RavenPlan::Sq(2150.) ||
         RavenPlan::Dist2(p,Fens)<RavenPlan::Sq(2450.) ||
         RavenPlan::Dist2(p,Plains)<RavenPlan::Sq(1850.);
 }
 inline int TreeId(Point p)
 {
  // Two 15-bit axes at 10 cm precision, including the offshore islands.
  return 0x40000000 + (int(std::round(p.x*.1))+16384)*32768 + int(std::round(p.y*.1))+16384;
 }

 // The garden checks include plot footprints, alleys, canals, bridges and
 // shrubs. Seed each herb independently so a blocked site cannot renumber others.
 template<class Plant>
 void Gardens(const std::vector<RavenPlan::Plot>& plots,const std::vector<RavenPlan::Lane>& lanes,
              const std::vector<RavenPlan::Planting>& growth,Plant plant)
 {
  using namespace Spellcraft;
  const Point centers[]={RavenPlan::Inn,RavenPlan::Shops[2],RavenPlan::Pub,RavenPlan::Guild,
                         {-35000.,0.},{-12400.,-800.}};
  for(int bed=0;bed<6;++bed)
  {
   for(int kind=0;kind<=Ginseng;++kind)
   {
    if(kind==BloodMoss) continue;
    for(int n=0;n<90;++n)
    {
     const double angle=(kind*17+bed*11+n)*2.39996323;
     const double r=840.+(n*179+kind*73)%1450;
     const Point p{centers[bed].x+r*std::cos(angle),centers[bed].y+r*std::sin(angle)};
     if(!RavenPlan::GardenSite(p,115.,plots,lanes) || RavenPlan::StreetBlocked(p,plots)) continue;
     bool blocked=false;
     for(const auto& other:growth)
      if(RavenPlan::Dist2(other.foot,p)<RavenPlan::Sq(other.species<RavenPlan::TreeKinds?155.:other.radius+60.))
      {blocked=true;break;}
     if(!blocked && plant(100000+bed*10000+kind*100+n,kind,p)) break;
    }
   }
  }
 }

 // Scarce species occupy the banks of actual pools and the forest floor.
 // The wet centre is passable but never contains a pickup.
 template<class Plant>
 void Rare(Plant plant)
 {
  using namespace Spellcraft;
  for(int i=0;i<3;++i)
  {
   const auto& pool=Marsh[i];
   for(int n=0;n<9;++n)
   {
    const int kind=i==2?(n%3?Bloodleaf:Mandrake):n%3==0?BloodMoss:n%3==1?Nightshade:Mandrake;
    for(int j=0;j<6;++j)
    {
     const double t=n*6.283185307/9.+i*.73+j*.07;
     const Point p=pool.at(t,1.18+.105*j+.11*(n%2));
     if(!Wet(p) && RavenPlan::Harbor2(p)>1.35 && plant(200000+i*1000+n*10+j,kind,p)) break;
    }
   }
  }
  for(int n=0;n<13;++n)
  {
   for(int j=0;j<7;++j)
   {
    const double t=n*2.39996323+j*.12, r=340.+n*98.+33.*j;
    const Point p{Spiritwood.x+r*std::cos(t),Spiritwood.y+r*std::sin(t)};
    if(plant(210000+n*10+j,n%2?BloodMoss:Nightshade,p)) break;
   }
  }
 }

 inline bool Meadow(Point p)
 {
  // Exclude both settlements, the castle, ruins, mill, moat, southern
  // valley quest items and authored marsh/forest. Preserve the road verges.
  return std::abs(p.y)>680. && !(p.x>-40900. && p.x<13500. && std::abs(p.y)<12700.) &&
   !InRegion(p) && RavenPlan::Harbor2(p)>1.42 && RavenPlan::Dist2(p,RavenPlan::Mill)>RavenPlan::Sq(2100.);
 }
 template<class Plant>
 void Meadows(Plant plant)
 {
  for(int kind=0;kind<10;++kind)
  {
   std::uint32_t seed=72319u+kind*19703u;
   const auto roll=[&](){seed=seed*1664525u+1013904223u;return double(seed>>8)/16777216.;};
   int planted=0;
   for(int n=0;n<5000 && planted<600;++n)
   {
    const Point p{(roll()-.5)*118000.,(roll()-.5)*106000.};
    if(Meadow(p) && plant(1+kind*5000+n,kind,p)) ++planted;
   }
  }
 }
}
