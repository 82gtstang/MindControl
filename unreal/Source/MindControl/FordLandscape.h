#pragma once
#include "RavenGardens.h"

// Ground distances in cm. The six tree and six bank designs have the
// same order as the T and G plates in the Ravenshollow render study.
namespace Ford
{
using RavenPlan::Point;
enum Tree { Willow, Oak, Birch, Spruce, Apple, Maple, Trees };
enum Shrub { Hazel, Juniper, Rose, Heath, Shrubs };
inline constexpr const char* TreeMesh[]={"Grove_FordWillow","Grove_FordOak","Grove_FordBirch",
                                       "Grove_FordSpruce","Grove_FordApple","Grove_FordMaple"};
inline constexpr const char* ShrubMesh[]={"Grove_FordHazel","Grove_FordJuniper","Grove_FordRose","Bank_Heather"};
static_assert(sizeof(TreeMesh)/sizeof(*TreeMesh)==Trees);
static_assert(sizeof(ShrubMesh)/sizeof(*ShrubMesh)==Shrubs);
static_assert(RavenPlan::TreeKinds+Shrubs==RavenPlan::Species);
inline constexpr double Radius[Trees]={715.,598.,444.,405.,455.,465.};
inline constexpr double Height[Trees]={810.,894.,883.,886.,624.,774.};
inline int GardenTree(const RavenPlan::Planting& tree)
{
 if(tree.species==1)
  return tree.foot.x>-27600. && std::abs(tree.foot.y)<6800.?Apple:Maple;
 if(tree.species==4)
 {
  if(tree.foot.y>8350.) return Maple;
  if(tree.foot.y>4400.) return Birch;
  if(tree.foot.y>1300.) return Apple;
  return Willow;
 }
 return tree.species==3?Spruce:tree.species==2?Birch:Oak;
}
// Old plot indices describe the available growing space. Preserve them
// for saves, herb clearance and the layout seed. Only the model changes.
struct Specimen
{
 bool tree;
 int kind;
 double size;
 const char* mesh() const {return tree?TreeMesh[kind]:ShrubMesh[kind];}
};
inline Specimen InGarden(const RavenPlan::Planting& site)
{
 if(site.species<RavenPlan::TreeKinds)
 {
  const int kind=GardenTree(site);
  return {true,kind,site.scale*std::min(1.,RavenPlan::Crown[site.species]/Radius[kind])};
 }
 const int kind=site.species-RavenPlan::TreeKinds;
 // Heather is a compact bank plant. Let it fill the wider garden beds.
 return {false,kind,site.scale*(kind==Heath?1.67:1.)};
}
inline int WoodlandTree(int region,int index)
{
 if(region==0) return index%3?Spruce:Maple;
 return region==1?Willow:Birch;
}
// Sample a loose understory without advancing the stream for trees or
// harvest IDs. Use the same species on the mainland and on island slopes.
struct Underplant {Point foot;int kind;double scale,yaw;};
inline Underplant Companion(Point p,int tree)
{
 const auto x=static_cast<std::uint32_t>(std::lround(p.x));
 const auto y=static_cast<std::uint32_t>(std::lround(p.y));
 const auto seed=(x*1597334677u)^(y*3812015801u);
 const double turn=double(seed%360)*.017453292519943295;
 const double r=185.+double((seed>>10)%148);
 const int choose=int((seed>>19)%4);
 const int kind=choose==0?Heath:choose==1?Hazel:tree==Spruce?Juniper:choose==2?Rose:Juniper;
 return {{p.x+r*std::cos(turn),p.y+r*std::sin(turn)},kind,
          (.62+double((seed>>24)%36)*.01)*(kind==Heath?1.45:1.),double((seed>>13)%360)};
}
inline double Ease(double t)
{
 t=std::clamp(t,0.,1.);
 return t*t*(3.-2.*t);
}
// G1 meadow, G2 woodland, G3 cobbles, G4 spring, G5 shingle, G6 heather.
// Morph the ground palette across six metres instead of hard region edges.
inline double Profile(Point p)
{
 double band=0.;
 for(double border:{-4200.,-1200.,1800.,4800.,7800.})
  band+=Ease((p.y-border+300.)/600.);
 const double basin=1.-Ease((std::sqrt(RavenPlan::Harbor2(p))-1.15)/.17);
 return (band+(4.-band)*basin)*.2;
}
inline double Wet(Point p,double z)
{
 const double channel=1.-Ease((std::abs(p.x-RavenPlan::Canal(p.y))-549.)/157.);
 const double inlet=1.-Ease((std::sqrt(RavenPlan::Harbor2(p))-1.036)/.062);
 const double river=channel*Ease((p.y+10400.)/600.)*(1.-Ease((p.y-11000.)/520.));
 return std::max(river,inlet)*(1.-Ease((z+97.)/85.));
}
inline double Crossing(double y)
{
 double d=1.e8;
 for(double b:RavenPlan::Bridges) d=std::min(d,std::abs(y-b));
 return d;
}
// Mirror the analytic trails in ford_ground.py. The track swings inland
// at bridge parapets. It sits between the water and the existing trunks.
inline double TrailX(double y,double side)
{
 const double turn=1.-Ease((Crossing(y)-240.)/370.);
 return RavenPlan::Canal(y)+side*(755.+32.*std::sin(.00193*y+.5*side)+14.*std::sin(.0047*y)+346.*turn);
}
inline double TrailYaw(double y,double side)
{
 return -std::atan2(TrailX(y+20.,side)-TrailX(y-20.,side),40.)*57.29577951308232;
}
inline bool Landing(Point p)
{
 for(double x:{-35900.,-37200.,-38500.})
  if(std::abs(p.x-x)<356. && std::abs(p.y+7690.)<1300.) return true;
 return false;
}
inline bool ClearSite(Point p,double width,const std::vector<RavenPlan::Plot>& plots,
                      const std::vector<RavenPlan::Lane>& roads)
{
 if(Landing(p) || RavenPlan::BesideWall(p,width)) return false;
 for(const auto& box:plots) if(RavenPlan::Contains(box,p,width+22.)) return false;
 for(const auto& lane:roads)
  if(RavenPlan::Segment2(p,lane.a,lane.b)<RavenPlan::Sq(lane.width*.5+width+15.)) return false;
 return true;
}
// One low limestone spring between the main and abbey bridges.
// Reuse this anchor for the lip, the falling sheet and its frame of rocks.
inline constexpr double SpringY=3320.;
inline Point SpringLip(){return {RavenPlan::Canal(SpringY)+605.,SpringY};}
enum Detail { Fern, Heather, MossRock, Limestone, Pebbles, Rush, Cobbles, Wall, Meadow, Sedge, Details };
// Reuse the same collision policy for instanced rocks in town and on streamed tiles.
inline constexpr bool SolidDetail(int kind)
{
 return kind==MossRock || kind==Limestone || kind==Pebbles || kind==Wall || kind==Cobbles;
}
struct Accent { int kind; Point foot; double yaw,size; };

// Fixed independent seed. Decorations do not consume the gameplay random
// stream or move plants that are referenced by saved IDs.
template<class Emit>
inline void Banks(const std::vector<RavenPlan::Plot>& plots,const std::vector<RavenPlan::Lane>& roads,
                  Emit emit)
{
 std::uint32_t state=911221;
 const auto dice=[&](){state=state*1664525u+1013904223u;return double(state>>8)/16777216.;};
 const auto scatter=[&](int kind,Point p,double size)
 {
  const double yaw=360.*dice();
  if(!Landing(p) && (RavenPlan::Harbor2(p)<1.45 || Crossing(p.y)>394.))
   emit(Accent{kind,p,yaw,size});
 };
 for(double side:{-1.,1.})
 {
  for(double y=-7900.;y<10800.;y+=49.+dice()*39.)
  {
   const double cx=RavenPlan::Canal(y);
   const Point edge{cx+side*(546.+dice()*42.),y};
   if(Crossing(y)<454. || RavenPlan::Harbor2(edge)<1.151 || Landing(edge)) continue;
   const int kind=int(Profile(edge)*5.+.5);
   if(dice()<.81) scatter(Pebbles,edge,.63+dice()*.58);
   if(dice()<.25 || kind==3)
    scatter(kind==3?Limestone:MossRock,{cx+side*(511.+dice()*58.),y+35.},
            kind==3?.83+dice()*.58:.38+dice()*.47);
   if(dice()<(kind==4?.84:.25))
    scatter(kind==4?Rush:Sedge,{cx+side*(573.+dice()*31.),y},.68+dice()*.49);
   const double path=TrailX(y,side);
   for(int n=0;n<3;++n)
   {
    const Point fringe{path+side*(135.+dice()*249.),y+dice()*65.};
    if(!ClearSite(fringe,47.,plots,roads) || RavenPlan::Harbor2(fringe)<1.23) continue;
    const int species=kind==0?Meadow:kind==1?Fern:kind==2?Sedge:
     kind==3?Limestone:kind==4?Rush:Heather;
    scatter(species,fringe,.60+dice()*.59);
    if(n==0 && kind!=3 && dice()<.28)
     scatter(MossRock,{fringe.x+side*36.,fringe.y+38.},.46+dice()*.64);
   }
   if(kind!=2 && dice()<.28) scatter(Pebbles,{path+side*(dice()-.5)*139.,y},.24+dice()*.26);
  }
  // G3. Align short sections with the path tangent. A gap at the bridge
  // keeps both approaches accessible and the city lane continuous.
  for(double y=-1120.;y<=1740.;)
  {
   const Point p{TrailX(y,side),y};
   const double yaw=TrailYaw(y,side);
   const double advance=98.*std::cos(yaw*.017453292519943295);
   if(Crossing(y)>440. && ClearSite(p,66.,plots,roads))
    emit(Accent{Cobbles,p,yaw+(int(y/98.)%2?180.:0.),1.});
   y+=advance;
  }
  for(double y=-1040.;y<1720.;y+=148.)
  {
   const Point p{TrailX(y,side)+side*161.,y};
   if(Crossing(y)>650. && ClearSite(p,88.,plots,roads))
    emit(Accent{Wall,p,TrailYaw(y,side)+(int(y/148.)%2?180.:0.),1.});
  }
 }
 // G5. Continue the pebble bed below the waterline and alternate rushes
 // and rock outcrops. Leave the docks and the canal mouth unobstructed.
 for(int i=0;i<360;++i)
 {
  const double a=i*.017453292519943295;
  const auto at=[&](double r){return Point{-37200.+3800.*r*std::cos(a),-10400.+3400.*r*std::sin(a)};};
  const Point edge=at(1.038);
  if(Landing(edge) || RavenPlan::InChannel(edge,900.) || RavenPlan::BesideWall(edge,70.)) continue;
  scatter(Pebbles,at(1.02+dice()*.034),.94+dice()*.48);
  if(dice()<.41) scatter(dice()<.55?Limestone:MossRock,at(1.025+dice()*.028),.48+dice()*.84);
  if(std::cos(a*13.)+dice()>.52) scatter(Rush,at(1.051+dice()*.027),.71+dice()*.62);
  const Point verge=at(1.18+dice()*.05);
  if(!RavenPlan::InChannel(verge,1320.) && ClearSite(verge,80.,plots,roads))
   scatter(i%5==0?Heather:i%3==0?Fern:Meadow,verge,.71+dice()*.61);
 }
}

// A row of full-size specimens on the outer lip of the harbor. Use the
// actual site checks to leave all existing approaches to the town open.
template<class Emit>
inline void HarborTrees(const std::vector<RavenPlan::Plot>& plots,const std::vector<RavenPlan::Lane>& roads,
                        Emit emit)
{
 for(int i=0;i<24;++i)
 {
  const double a=(i+.16*std::sin(i*5.4))*.2617993877991494;
  const double r=1.32+.048*std::sin(3.72*i);
  const Point p{-37200.+3800.*r*std::cos(a),-10400.+3400.*r*std::sin(a)};
  const int kind=i%Trees;
  if(RavenPlan::InChannel(p,1710.) || !ClearSite(p,Radius[kind]*.58,plots,roads)) continue;
  emit(kind,p,.73+.17*std::cos(i*3.71),i*137.51);
 }
}
}
