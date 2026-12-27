#include "RavenGardens.h"
#include "RavenFootTraffic.h"
#include <iostream>
#include <fstream>
#include <cassert>
#include <array>
using namespace RavenPlan;

int main(int argc,char** argv)
{
 std::ofstream out;
 if(argc>1) out.open(argv[1]);
 struct Oriented {Point pos,front; double w,d;};
 std::vector<Oriented> footprints;
 std::vector<Plot> plots;
 std::vector<Point> doors,curbs;
 int errors=0;
 const auto check=[&](bool good,const char* what,Point at)
 {
  if(!good){++errors;std::cerr<<what<<" at "<<at.x<<" "<<at.y<<"\n";}
 };
 const auto place=[&](const char* mesh,Point p,double hx,double hy,int yaw=0)
 {
  const double a=yaw*3.141592653589793/180.;
  const Point front{std::sin(a),-std::cos(a)};
  const double depth=hy,w=hx;
  footprints.push_back({p,front,w,depth});
  hx=w*std::abs(front.y)+depth*std::abs(front.x);
  hy=w*std::abs(front.x)+depth*std::abs(front.y);
  for(auto q:plots) check(!Contains({{q.lo.x-hx,q.lo.y-hy},{q.hi.x+hx,q.hi.y+hy}},p,110),"plot overlap",p);
  plots.push_back({{p.x-hx,p.y-hy},{p.x+hx,p.y+hy}});
  for(double x:{p.x-hx,p.x+hx}) for(double y:{p.y-hy,p.y+hy})
  {
   check(!InChannel({x,y},720),"channel",p);
   check(y>SideAt(WestWall,x)+150 && y<SideAt(EastWall,x)-150,"curtain",p);
   check(!BesideWall({x,y},80),"tower",p);
  }
  doors.push_back({p.x+front.x*(depth-45),p.y+front.y*(depth-45)});
  curbs.push_back({p.x+front.x*(depth+295),p.y+front.y*(depth+295)});
  out<<"building "<<mesh<<" "<<p.x<<" "<<p.y<<" "<<yaw<<"\n";
 };
 place("Stag_Inn",Inn,948,683);
 place("General_Store",Store,676,535);
 place("Guild_Hall",Guild,826,635);
 place("Pub",{Pub.x,Pub.y+480},650,960);
 place("Town_Temple",Temple,648,849);
 place("A2_Armory",Shops[0],753,903,180);
 place("Blacksmith_Shop",Shops[1],753,903,180);
 place("Sorcerer_Shop",Shops[2],753,903,180);
 const char* houses[]={"","H5_Cottage_OneStory","H5_Cottage_TwoStory","H5_Cottage"};
 const double halfx[]={0,498,576,603},halfy[]={0,606,660,703};
 for(const auto& h:Homes)
 {
  if(&h==Homes) place("Secret",h.pos,210,210);
  else place(houses[h.floors],h.pos,halfx[h.floors],halfy[h.floors],h.yaw);
 }
 Streets streets(plots);
 check(streets.Arteries(),"approach",Gate);
 for(std::size_t i=0;i<doors.size();++i)
 {
  for(std::size_t j=0;j<plots.size();++j) if(i!=j)
   check(!Contains(plots[j],curbs[i],110),"blocked door",doors[i]);
  check(!InChannel(curbs[i],730),"door on water",doors[i]);
  check(streets.Link(doors[i],curbs[i]),"no street",curbs[i]);
 }
 for(auto p:curbs) for(int shop=5;shop<=7;++shop)
 {
  const auto trip=streets.Commute(p,curbs[shop]);
  check(!trip.empty(),"isolated",p);
  for(auto step:trip)
  {
   check(!StreetBlocked(step,plots),"blocked commute",step);
   for(int i=0;i<8;++i)
   {
    const auto merchant=Merchant(i);
    check(Dist2(step,merchant)>Sq(90.),"merchant blocks route",step);
   }
  }
 }
 for(auto w:WestWall) out<<"west "<<w.x<<" "<<w.y<<"\n";
 for(auto w:EastWall) out<<"east "<<w.x<<" "<<w.y<<"\n";
 for(double y=RiverWest;y<=RiverEast;y+=100.) out<<"river "<<Canal(y)<<" "<<y<<"\n";
 for(double y:Bridges)
 {
  out<<"bridge "<<Canal(y)<<" "<<y<<"\n";
  const auto crossing=streets.Commute({Canal(y)-1200.,y},{Canal(y)+1200.,y});
  check(!crossing.empty() && crossing.size()<19,"bridge", {Canal(y),y});
  for(auto step:crossing) if(InChannel(step,875.)) check(std::abs(step.y-y)<125.,"wrong crossing",step);
 }
 for(auto lane:streets.lanes)
 {
  out<<"road "<<lane.a.x<<" "<<lane.a.y<<" "<<lane.b.x<<" "<<lane.b.y<<" "<<lane.width<<"\n";
  for(int n=0;n<=40;++n)
  {
   const Point p{lane.a.x+(lane.b.x-lane.a.x)*n/40.,lane.a.y+(lane.b.y-lane.a.y)*n/40.};
   if(InChannel(p,715) && !OnBridge(p,125)) {check(false,"lane in water",p);break;}
   for(auto b:footprints)
   {
    const double dx=p.x-b.pos.x,dy=p.y-b.pos.y;
    if(std::abs(dx*b.front.x+dy*b.front.y)<b.d-50 && std::abs(dx*b.front.y-dy*b.front.x)<b.w-50)
    {check(false,"lane in house",p);break;}
   }
  }
 }
 const char* species[]={"Oak","Elm","Birch","Pine","Willow","Hazel","Juniper","Rose","Heather"};
 std::array<int,Species> numbers{};
 auto plants=Gardens(plots,streets.lanes);
 for(auto p:plants)
 {
  check(GardenSite(p.foot,p.radius,plots,streets.lanes),"plant conflict",p.foot);
  ++numbers[p.species];
  out<<"plant Grove_"<<species[p.species]<<" "<<p.foot.x<<" "<<p.foot.y<<" "<<p.yaw<<" "<<p.scale<<"\n";
 }
 std::cout<<plots.size()<<" entries, "<<streets.lanes.size()<<" lanes, "<<plants.size()<<" plantings\n";
 for(int i=0;i<Species;++i){std::cout<<species[i]<<" "<<numbers[i]<<" ";assert(numbers[i]>0);}
 std::cout<<"\n";
 assert(plants.size()==1390);
 // Exercise the same paths and avoidance used by the Android game. Include
 // an obstruction on the fountain approach and several full bridge crossings.
 FootTraffic crowd(std::move(streets),curbs);
 static_assert(WalkerCount==50 && PatrolCount==16);
 std::array<unsigned,PatrolCount> visited{};
 for(int frame=0;frame<12000;++frame)
 {
  crowd.Advance(.05,{-24500.,880.});
  for(int i=0;i<WalkerCount;++i)
  {
   const auto& w=crowd.people[i];
   if(i<PatrolCount) visited[i]|=1u<<w.post;
   assert(w.route.size()>=2);
   assert(std::isfinite(w.at.x) && std::isfinite(w.at.y));
   for(int j=0;j<i;++j) assert(Dist2(w.at,crowd.people[j].at)>Sq(60.));
   if(frame%10) continue;
   assert(Dist2(w.at,Market)>Sq(510.));
   for(int stall=0;stall<8;++stall) assert(Dist2(w.at,Stall(stall))>Sq(265.));
   for(auto b:plots) assert(!Contains(b,w.at,60.));
   if(InChannel(w.at,700.)) assert(OnBridge(w.at,140.));
  }
 }
 for(auto posts:visited) assert(posts==7u);
 for(auto& w:crowd.people) assert(w.walked>45000.);
 std::cout<<"50 walkers completed a 10-minute simulation, all 16 patrols visited every post\n";
 return errors?1:0;
}
