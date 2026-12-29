#include "RavenGardens.h"
#include "FordLandscape.h"
#include "GatheringSites.h"
#include <set>
#include "RavenFootTraffic.h"
#include <iostream>
#include <fstream>
#include <cassert>
#include <array>
#include <string_view>
using namespace RavenPlan;

int main(int argc,char** argv)
{
 static_assert(Ford::SolidDetail(Ford::Limestone) && Ford::SolidDetail(Ford::MossRock));
 static_assert(Ford::SolidDetail(Ford::Pebbles) && Ford::SolidDetail(Ford::Cobbles) && Ford::SolidDetail(Ford::Wall));
 static_assert(!Ford::SolidDetail(Ford::Sedge) && !Ford::SolidDetail(Ford::Fern) && !Ford::SolidDetail(Ford::Rush));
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
 std::array<int,Ford::Trees> treeCounts{};
 std::array<int,Ford::Shrubs> shrubCounts{};
 std::array<int,Ford::Shrubs> understory{};
 int trunkTotal=0,shrubTotal=0;
 auto plants=Gardens(plots,streets.lanes);
 for(auto p:plants)
 {
  check(GardenSite(p.foot,p.radius,plots,streets.lanes),"plant conflict",p.foot);
  const auto form=Ford::InGarden(p);
  assert(form.tree==(p.species<TreeKinds));
  assert(form.size>0. && form.kind>=0);
  if(form.tree)
  {
   assert(form.kind<Ford::Trees && Ford::Radius[form.kind]*form.size<=p.radius+.001);
   ++treeCounts[form.kind];
   ++trunkTotal;
   const auto bush=Ford::Companion(p.foot,form.kind);
   assert(bush.kind>=0 && bush.kind<Ford::Shrubs && bush.scale>0.);
   assert(Dist2(bush.foot,p.foot)>=Sq(184.) && Dist2(bush.foot,p.foot)<Sq(334.));
   ++understory[bush.kind];
  }
  else
  {
   assert(form.kind<Ford::Shrubs);
   ++shrubCounts[form.kind];
   ++shrubTotal;
  }
  const std::string_view id(form.mesh());
  assert(id.find("Grove_Ford")==0 || id=="Bank_Heather");
  out<<"plant "<<id<<" "<<p.foot.x<<" "<<p.foot.y<<" "<<p.yaw<<" "<<form.size<<"\n";
 }
 std::cout<<plots.size()<<" entries, "<<streets.lanes.size()<<" lanes, "<<plants.size()<<" plantings\n";
 for(int i=0;i<Ford::Trees;++i)
 {
  std::cout<<Ford::TreeMesh[i]<<" "<<treeCounts[i]<<" ";
  assert(treeCounts[i]>0);
 }
 std::cout<<"\n";
 for(int i=0;i<Ford::Shrubs;++i)
 {
  std::cout<<Ford::ShrubMesh[i]<<" "<<shrubCounts[i]<<" ";
  assert(shrubCounts[i]>0 && understory[i]>0);
 }
 std::cout<<"\n";
 assert(trunkTotal==410 && shrubTotal==980);
 assert(Ford::WoodlandTree(0,1)==Ford::Spruce && Ford::WoodlandTree(0,0)==Ford::Maple);
 assert(Ford::WoodlandTree(1,0)==Ford::Willow && Ford::WoodlandTree(2,1)==Ford::Birch);
 int canalTrees=0;
 bool nearExit=false;
 for(auto p:plants) if(CanalTreeSite(p))
 {
  ++canalTrees;
  assert(p.species<TreeKinds && !InChannel(p.foot,800.));
  if(Dist2(p.foot,{-33556.,-1280.})<Sq(1000.)) nearExit=true;
 }
 std::array<int,4> tufts{};
 CanalGrass(plots,streets.lanes,[&](Point p,bool sedge,double scale,double yaw)
 {
  const double x=p.x-Canal(p.y);
  ++tufts[(x>0.?2:0)+(sedge?1:0)];
  assert(scale>.6 && scale<1.3 && yaw>=0. && yaw<360.);
  assert(!OnBridge(p,485.) && std::abs(p.y+1280.)>=180. && Harbor2(p)>1.27);
  if(sedge) assert(std::abs(x)>560. && std::abs(x)<600.);
  else assert(GardenSite(p,56.,plots,streets.lanes) && std::abs(x)>745.);
 });
 assert(canalTrees==17 && nearExit);
 for(auto count:tufts) assert(count>0 && count<350);
 std::cout<<canalTrees<<" canal tree sites, "<<tufts[0]+tufts[2]<<" meadow clumps and "
          <<tufts[1]+tufts[3]<<" sedges clear the spans and central landing\n";
 // Exercise the Android placement plan independently of Unreal's runtime
 // traces. All bank accents are visual, trunks still have collision.
 {
  std::array<int,Ford::Details> details{};
  int harborTrees=0;
  Ford::HarborTrees(plots,streets.lanes,[&](int kind,Point p,double scale,double yaw)
  {
   assert(kind>=0 && kind<Ford::Trees && scale>0 && std::isfinite(yaw));
   assert(Harbor2(p)>1.55 && !Ford::Landing(p) && !InChannel(p,1710.));
   ++harborTrees;
  });
  assert(harborTrees>=6);
  Ford::Banks(plots,streets.lanes,[&](const Ford::Accent& a)
  {
   const auto p=a.foot;
   assert(a.kind>=0 && a.kind<Ford::Details && a.size>0 && std::isfinite(a.yaw));
   assert(!Ford::Landing(p) && std::isfinite(p.x) && std::isfinite(p.y));
   assert(Harbor2(p)<1.45 || Ford::Crossing(p.y)>390.);
   if(a.kind==Ford::Wall || a.kind==Ford::Cobbles)
    assert(Harbor2(p)>1.24 && !InChannel(p,650.) && Ford::ClearSite(p,64.,plots,streets.lanes));
   ++details[a.kind];
  });
  int total=0;
  for(auto count:details) {assert(count>0);total+=count;}
  double clearance=1.e6;
  for(double side:{-1.,1.})
   for(double y=-7100.;y<=10400.;y+=10.)
   {
    const Point p{Ford::TrailX(y,side),y};
    assert(!InChannel(p,700.) && !Ford::Landing(p) && Harbor2(p)>1.11);
    assert(Ford::Crossing(y)>225. || !InChannel(p,1040.));
    assert(Ford::Profile(p)>=0. && Ford::Profile(p)<=1.00001);
    assert(Ford::Wet(p,-20.)==0.);
    for(const auto& tree:plants) if(tree.species<TreeKinds)
     clearance=std::min(clearance,std::sqrt(Dist2(p,tree.foot))-25.*tree.scale);
   }
  std::cout<<"Six tree species, "<<harborTrees<<" harbor sites and "<<total
           <<" river details ("<<details[Ford::Cobbles]<<" paved, "<<details[Ford::Wall]
           <<" wall). Minimum trail to trunk clearance "<<clearance<<" cm"<<std::endl;
  assert(clearance>50.);
  assert(Ford::TrailX(Ford::SpringY,1.)-Ford::SpringLip().x>130.);
 }
 // Exercise the same candidate paths that precede Unreal's final surface
 // ray cast. Include real building, road, garden and harbor footprints.
 {
  std::set<int> ids;
  for(auto p:plants) if(p.species<TreeKinds) assert(ids.insert(GatheringSites::TreeId(p.foot)).second);
  std::array<int,Spellcraft::Wood> town{},wild{},rare{};
  std::vector<Point> picked;
  const auto plant=[&](int id,int k,Point p)
  {
   for(auto other:picked) if(Dist2(other,p)<Sq(164.)) return false;
   assert(id>0 && ids.insert(id).second);
   assert(!GatheringSites::Wet(p) && Harbor2(p)>1.35);
   for(auto plot:plots) assert(!Contains(plot,p,110.));
   if(id<100000)
   {
    assert(GatheringSites::Meadow(p));
    ++wild.at(k);
   }
   else if(id<200000)
   {
    assert(!StreetBlocked(p,plots) && GardenSite(p,115.,plots,streets.lanes));
    for(auto other:plants) assert(Dist2(p,other.foot)>Sq(other.species<TreeKinds?155.:other.radius+60.));
    ++town.at(k);
   }
   else
   {
    assert(GatheringSites::InRegion(p) && p.x<Gate.x-1100.);
    if(k==Spellcraft::Mandrake) assert(p.y<0.);
    if(k==Spellcraft::Nightshade || k==Spellcraft::BloodMoss) assert(Dist2(p,GatheringSites::Plains)>Sq(1800.));
    ++rare.at(k);
   }
   picked.push_back(p);
   return true;
  };
  GatheringSites::Gardens(plots,streets.lanes,plants,plant);
  GatheringSites::Rare(plant);
  GatheringSites::Meadows(plant);
  for(int k=0;k<10;++k) assert(town[k]>=4 && wild[k]==600);
  assert(town[Spellcraft::Ginseng]>=4 && town[Spellcraft::Garlic]>=4);
  assert(rare[Spellcraft::BloodMoss]>=10 && rare[Spellcraft::Mandrake]>=8 && rare[Spellcraft::Nightshade]>=10);
  std::cout<<picked.size()<<" candidate herb sites, "<<rare[Spellcraft::BloodMoss]<<" moss, "
           <<rare[Spellcraft::Mandrake]<<" mandrake and "<<rare[Spellcraft::Nightshade]<<" nightshade\n";
 }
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
