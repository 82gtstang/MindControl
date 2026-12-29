#pragma once
#include "FrontierPlan.h"
#include "FordLandscape.h"
#include <vector>

// All geometry here is local to the town centre, in centimetres. Eight
// unbroken avenues run from the country roads to the market paving.
namespace Frontier::Borough
{
inline Point Shift(Point p,Point along,double distance)
{
 return {p.x+along.x*distance,p.y+along.y*distance};
}
inline Point Right(Point p) {return {-p.y,p.x};}
inline Point Bearing(double sector)
{
 const double a=sector*.7853981633974483;
 return {std::cos(a),std::sin(a)};
}
enum Building { Low, Mid, Tall, Temple, Guild, Store, Smith, Armory, Arcane, Inn, Types };
struct House {const char* mesh;double halfWidth,halfDepth;};
inline constexpr House Models[]={
 {"H5_Cottage_OneStory",498,606},{"H5_Cottage_TwoStory",576,660},{"H5_Cottage",603,703},
 {"Town_Temple",648,849},{"Guild_Hall",826,635},{"General_Store",676,535},
 {"Blacksmith_Shop",753,903},{"A2_Armory",753,903},{"Sorcerer_Shop",753,903},
 {"Stag_Inn",1010,735}};
static_assert(sizeof(Models)/sizeof(*Models)==Types);

struct Lot {Point base,front;Building kind;};
// One inn on the outer crescent per district. The same plot drives mesh,
// path, sign and travel. Land facing the front door on the paved approach.
inline constexpr int InnWard(int town) {return (3*town+1)%8;}
inline constexpr double OuterRoad(int town) {return 10050.+(town*263)%350;}
inline constexpr double InnRadius(int town) {return OuterRoad(town)+1710.;}
inline Lot InnLot(int town)
{
 const auto outward=Bearing(InnWard(town)+.5);
 return {Shift({},outward,InnRadius(town)),{-outward.x,-outward.y},Inn};
}
inline Point InnApproach(int town)
{
 const auto lot=InnLot(town);
 const auto offset=Shift(lot.base,lot.front,Models[Inn].halfDepth+325.);
 const auto center=Towns[town].center;
 return {center.x+offset.x,center.y+offset.y};
}
enum Street { Path, Crescent, Avenue };
struct Lane {Point start,axis;double length,width;Street kind;};
struct Plant {Point at;bool tree;int kind;double scale,yaw;};
struct Sign {Point foot,front;};
struct Booth {Point at,front;int staff;};
inline constexpr int Sellers=4;
inline constexpr int Signature[]={Ford::Maple,Ford::Spruce,Ford::Birch,Ford::Maple,
                                  Ford::Apple,Ford::Willow,Ford::Oak,Ford::Birch};
static_assert(sizeof(Signature)/sizeof(*Signature)==Count);

inline Point SquareLamp(Point ray)
{
 return Shift(Shift({},ray,2150.),Right(ray),400.);
}
inline Point OuterLamp(Point ray)
{
 return Shift(Shift({},ray,11500.),Right(ray),-413.);
}
inline Point ShopSign(Lot lot)
{
 return Shift(Shift(lot.base,lot.front,Models[lot.kind].halfDepth+90.),Right(lot.front),230.);
}
inline Booth Counter(int town,int slot)
{
 const auto normal=Bearing(2*slot+(town%2)+.5);
 // Staff use the same stock and reagent flags as their Ravenshollow peers.
 constexpr int staff[][Sellers]={{0,1,2,3},{5,6,4,7},{5,1,4,3},{0,6,2,7}};
 return {Shift({},normal,1450.),{-normal.x,-normal.y},staff[town%4][(slot+town)%Sellers]};
}

struct Layout
{
 std::vector<Lot> lots;
 std::vector<Lane> roads;
 std::vector<Plant> garden;
 std::vector<Sign> signs;

 explicit Layout(int town)
 {
  // Each ward is faced along its own segment of the two octagonal streets.
  // The masks change dense rows to detached homes and orchard plots.
  constexpr int doubleRow[]={0x55,0xe3,0x99,0xb6,0x4d,0x1e,0xae,0xf1};
  constexpr int orchard[]={0x65,0xc2,0x1e,0xb1,0x3a,0x55,0x83,0x2c};
  const double inner=5580.+(town*137)%210;
  const double outer=OuterRoad(town);
  for(int ward=0;ward<8;++ward)
  {
   const auto ray=Bearing(ward),n=Bearing(ward+.5),side=Right(n);
   const auto local=[&](double radius,double offset){return Shift(Shift({},n,radius),side,offset);};
   roads.push_back({Shift({},ray,1875.),ray,TownRadius-1875.,520.,Avenue});
   signs.push_back({Shift(Shift({},ray,14100.),Right(ray),575.),ray});
   for(double radius:{inner,outer})
   {
    const double span=radius*.414213562373095;
    roads.push_back({local(radius,-span),side,2.*span,420.,Crescent});
   }

   const auto plant=[&](double radius,double offset,bool tree,int kind)
   {
    const int seed=static_cast<int>(garden.size())*113+town*67;
    const double size=(tree?.78:.68)+.01*(seed%16);
    garden.push_back({local(radius,offset),tree,kind,size,double(seed%360)});
   };
   const auto house=[&](double radius,double offset,bool outward,double street,Building kind)
   {
    const auto normal=outward?n:Point{-n.x,-n.y};
    const double depth=Models[kind].halfDepth;
    lots.push_back({local(radius,offset),normal,kind});
    // Start inside the eaves so even recessed thresholds reach paving.
    roads.push_back({local(street,offset),{-normal.x,-normal.y},
                     std::abs(street-radius)-depth+175.,kind<Temple?190.:280.,Path});
    for(double flank:{-380.,380.})
     plant(radius+(outward?1.:-1.)*(depth+146.),offset+flank,false,
           (town+ward+int(kind)+(flank>0.?1:0))%Ford::Shrubs);
   };
   const auto cottage=[&](int place)
   {
    return static_cast<Building>((town*5+ward*7+place*2)%3);
   };
   const int key=ward*47+town*71;
   const int civic=(ward+town*3)%8;
   // In the sectors occupied by booths, turn the front doors out to the
   // crescent. In the other sectors shops open directly onto the square.
   const bool out=(ward%2)==(town%2);
   house(4040.+key%140,0.,out,out?inner:1875.,
         civic<6?static_cast<Building>(Temple+civic):cottage(0));
   if(doubleRow[town]&(1<<ward))
   {
    house(inner+1570.+key%190,-1040.,false,inner,cottage(1));
    house(inner+1650.+key%90,1040.,false,inner,cottage(2));
   }
   else
   {
    const int sign=key%2?1:-1;
    house(inner+1630.+key%190,sign*650.,false,inner,cottage(3));
    plant(inner+1720.,-sign*1150.,true,Signature[town]);
   }
   const int grove=(orchard[town]&(1<<ward))?(key%3):-1;
   for(int k=0;k<3;++k)
   {
    const double offset=(k-1)*(1840.+key%210);
    if(k==1 && ward==InnWard(town)) house(InnRadius(town),0.,false,outer,Inn);
    else if(k==grove) plant(outer+1690.,offset,true,Signature[town]);
    else house(outer+1540.+(key+k*197)%335,offset,false,outer,cottage(4+k));
   }
   for(int k=0;k<3;++k)
   {
    const double offset=(k-1)*2020.+key%270-135.;
    plant(9050.+(key+k*37)%95,offset,true,k==1?Signature[town]:(town+ward+k)%Ford::Trees);
    plant(13640.,offset*1.15,true,k==1?(town+ward)%Ford::Trees:Signature[town]);
    for(double dx:{-225.,225.})
     plant(9220.,offset+dx,false,(ward+k+int(dx>0))%Ford::Shrubs);
   }
  }
 }
};

inline const Layout& Plan(int town)
{
 static const Layout districts[]={Layout(0),Layout(1),Layout(2),Layout(3),
                                  Layout(4),Layout(5),Layout(6),Layout(7)};
 return districts[town];
}
}
