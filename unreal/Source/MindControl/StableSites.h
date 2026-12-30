#pragma once
#include "FrontierPlan.h"
#include "RavenStreets.h"
#include <cmath>

// Local +X points out to the street. XY is the centre of the stable and
// Z is the finished floor, in world centimetres. The map, purchase check,
// scenery, display horses and delivery point all use the same transform.
namespace TownStables
{
inline constexpr int Original=Frontier::Count, Raven=Original+1, Count=Raven+1;
inline constexpr bool Valid(int index){return index>=0 && index<Count;}
struct Site
{
 Frontier::Point center,front;
 double floor,yaw;
 constexpr Frontier::Point at(double x,double y) const
 {
  return {center.x+x*front.x-y*front.y,center.y+x*front.y+y*front.x};
 }
};
inline constexpr Site Location(int index)
{
 // Keep the square and the market approach clear of the two local stables.
 if(index==Original)return {{950.,4530.},{1.,0.},-2.,0.};
 if(index==Raven)return {{-30300.,-1090.},{0.,1.},-2.,90.};
 if(index<0 || index>=Frontier::Count)return {};
 const auto town=Frontier::Towns[index].center;
 return {{town.x+1100.,town.y+14900.},{-1.,0.},Frontier::TownZ+18.,180.};
}
inline constexpr Frontier::Point Marker(int index){return Location(index).center;}
inline constexpr double Yaw(int index){return Location(index).yaw;}
// Keep this load to the right when looking in from Stonebrook's avenue.
// Local +X points towards the street, with the drawbar facing out.
inline constexpr int Stonebrook=0;
inline constexpr double WagonX=70.,WagonY=-650.;
inline constexpr bool HasWagon(int index){return index==Stonebrook;}
inline constexpr double DeliveryX=640., StallX=-30., StallY=231.;
inline constexpr double YardLift(int index){return index==Original?24.:5.;}
inline constexpr RavenPlan::Plot RavenReservation()
{
 constexpr auto p=Marker(Raven);
 return {{p.x-470.,p.y-330.},{p.x+470.,p.y+810.}};
}
// Wide approach along the open stall fronts, narrow aisle between them.
// Reject people behind a wall, passing on the street or on another level.
inline int ShopAt(double x,double y,double z)
{
 if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))return -1;
 for(int i=0;i<Count;++i)
 {
  const auto s=Location(i);
  if(z<s.floor-20. || z>s.floor+182.)continue;
  const double dx=x-s.center.x,dy=y-s.center.y;
  const double forward=dx*s.front.x+dy*s.front.y;
  const double side=std::abs(dy*s.front.x-dx*s.front.y);
  if((forward>=-157. && forward<=365. && side<=108.) ||
     (forward>=195. && forward<=365. && side<=337.))return i;
 }
 return -1;
}

enum Finish { Beam, Oak, Tile, Stone, Brass, Paint, Straw, Trim, Finishes };
struct Part
{
 Finish finish;
 double x,y,z,dx,dy,dz,roll=0.;
};
inline constexpr bool Solid(Finish finish){return finish<=Stone;}
template<class Emit>
inline void Build(int index,Emit emit)
{
 // Separate load-bearing timber from decorative boards and joinery.
 emit(Part{Stone,0,0,-16,468,712,32});
 const double lift=YardLift(index);
 emit(Part{Stone,514,0,lift-23,560,296,46});
 emit(Part{Oak,-220,0,155,18,690,310});
 for(int j=-9;j<=9;++j)emit(Part{Trim,-209,36.*j,151,6,4,302});
 for(double side:{-1.,1.})
 {
  emit(Part{Oak,0,side*344.,95,440,14,190});
  for(double x:{-218.,0.,218.})
  {
   emit(Part{Beam,x,side*343.,160,21,21,320});
   emit(Part{Stone,x,side*343.,24,29,29,48});
  }
  emit(Part{Beam,0,side*343.,311,500,25,24});
  // Stall clear width 198 cm and clear length 344 cm. Open over the
  // chest-height half doors so the animal can look out into the yard.
  emit(Part{Oak,-33,side*119.,56,360,13,112});
  emit(Part{Beam,145,side*119.,72,17,17,144});
  emit(Part{Oak,146,side*231.,51,13,210,102});
  for(double h:{11.,92.})emit(Part{Beam,156,side*231.,h,10,218,12});
  for(int j=-3;j<=3;++j)emit(Part{Trim,153,side*231.+27.*j,50,6,4,78});
  emit(Part{Trim,162,side*231.,51,6,211,10,side*22.});
  emit(Part{Brass,167,side*156.,88,7,19,11});
  emit(Part{Straw,StallX,side*StallY,1.,308,160,2});
  // Continuous pitched roof, overlapping ridge cap and timber fascia.
  emit(Part{Tile,0,side*193.,394,545,433,17,side*26.});
  for(double x:{-265.,265.})
   emit(Part{Beam,x,side*193.,379,16,437,21,side*26.});
  for(int j=1;j<8;++j)
   emit(Part{Trim,0,side*j*48.,499.-j*23.41,542,7,7,side*26.});
 }
 emit(Part{Beam,0,0,491,557,29,23});
 for(double x:{-217.,217.})
 {
  emit(Part{Beam,x,0,311,29,701,25});
  for(int j=0;j<7;++j)emit(Part{Trim,x,0,328.+j*21.,16,650.-j*87.,22});
 }
 // A gilt horseshoe above a painted hanging board.
 for(double side:{-1.,1.})emit(Part{Brass,252,side*138.,301,8,6,53});
 emit(Part{Brass,253,0,280,14,367,70});
 emit(Part{Paint,262,0,280,8,358,61});
 for(int j=0;j<12;++j)
 {
  const double a=(-120.+(j+.5)*20.)*.017453292519943295;
  emit(Part{Brass,239,41.*std::sin(a),389.-41.*std::cos(a),12,17,12,-a*57.29577951308232});
 }
}
}
