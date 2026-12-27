#pragma once
#include "RavenStreets.h"
#include <array>
#include <cstdint>
#include <utility>

namespace RavenPlan
{
// The numbered files and the patrol roster use the same order. Patrols return to
// their first post. The other walkers choose a new destination after each trip.
inline constexpr Point Beats[][3]={
 {{-25300,0},{-24500,-900},{-23700,0}}, {Gate,{-32900,0},{-35800,-2100}},
 {{-36000,2400},{-34100,5000},{-32900,0}}, {{-30000,8400},Temple,Guild},
 {{-37200,-6800},{-34200,-5200},Gate}, {{-24000,800},{-24400,-950},{-25300,400}},
 {{-10600,0},{-14300,-1700},{-16000,1800}}, {{-32300,0},Store,{-36200,0}},
 {{-14500,5400},{-19400,8700},Inn}, {{-16500,-4400},Shops[0],{-13200,-5100}},
 {{-19600,1000},Guild,{-22400,1600}}, {{-26800,1900},{-26000,1700},Store},
 {{-21300,-7250},Shops[2],{-22400,-2700}}, {{-29900,-4500},Shops[2],Store},
 {{-22500,5100},Temple,{-27200,7000}}, {{-18100,-1200},{-20600,-2000},{-22200,0}}
};
inline constexpr int PatrolCount=sizeof(Beats)/sizeof(Beats[0]), WalkerCount=50;
static_assert(PatrolCount==16);

struct Walker
{
 Point center{},at{},side{},forward{};
 double speed=0.,walked=0.;
 std::vector<Point> route;
 std::size_t next=1;
 int post=0;
 std::uint32_t seed=0;
 std::uint32_t Draw()
 {
  seed=1664525u*seed+1013904223u;
  return seed>>8;
 }
};

class FootTraffic
{
 Streets network;
 std::vector<Point> destinations;
 void Depart(int i, Point from)
 {
  auto& w=people[i];
  w.next=1;
  if(i<PatrolCount)
  {
   w.post=(w.post+1)%3;
   w.route=network.Commute(from,Beats[i][w.post]);
  }
  // Choose from real entrances, preferring local errands to crossing the
  // whole district. A closed or missing entrance cannot strand a walker.
  if(i>=PatrolCount || w.route.size()<2)
  {
   for(int k=0;k<12;++k)
   {
    const auto to=destinations[w.Draw()%destinations.size()];
    if(k<10 && (Dist2(to,from)<Sq(1500.) || Dist2(to,from)>Sq(13000.))) continue;
    w.route=network.Commute(from,to);
    if(w.route.size()>=2) break;
   }
  }
  if(w.route.size()<2) w.route=network.Commute(from,from.x<Market.x?Point{-23100.,0.}:Point{-25900.,0.});
 }
public:
 std::array<Walker,WalkerCount> people{};
 FootTraffic(Streets&& roads,std::vector<Point> entries):network(std::move(roads)),destinations(std::move(entries))
 {
  constexpr Point square[]={{-24500,950},{-24000,-700},{-25400,-400},{-23600,0},{-25200,800},{-24500,-1000}};
  for(Point p:square) destinations.push_back(p);
  for(int i=0;i<WalkerCount;++i)
  {
   auto& w=people[i];
   w.seed=257u+7919u*i;
   w.speed=i<PatrolCount?118.+w.Draw()%12:94.+w.Draw()%23;
   Point start=i<PatrolCount?Beats[i][0]:i<PatrolCount+6?square[i-PatrolCount]:Homes[(i*7)%45].pos;
   for(int k=0;k<24;++k)
   {
    Depart(i,start);
    if(w.route.size()<2) continue;
    w.center=w.route.front();
    bool taken=false;
    for(int j=0;j<i;++j) if(Dist2(w.center,people[j].center)<Sq(215.)) taken=true;
    if(!taken) break;
    start=destinations[w.Draw()%destinations.size()];
   }
   if(w.route.size()<2) continue;
   const auto p=w.route[1];
   const double d=std::sqrt(Dist2(p,w.center));
   w.forward={(p.x-w.center.x)/d,(p.y-w.center.y)/d};
   w.side={-43.*w.forward.y,43.*w.forward.x};
   w.at={w.center.x+w.side.x,w.center.y+w.side.y};
  }
 }

 // Called in small steps. Route progress is independent of animation visibility.
 // Stay right on two-way lanes, give the hero room and queue behind slower traffic.
 void Advance(double dt,Point hero)
 {
  for(int i=0;i<WalkerCount;++i)
  {
   auto& w=people[i];
   if(w.next>=w.route.size()) Depart(i,w.center);
   if(w.next>=w.route.size()) continue;
   const auto p=w.route[w.next];
   const double distance=std::sqrt(Dist2(p,w.center));
   const Point f{(p.x-w.center.x)/distance,(p.y-w.center.y)/distance};
   w.forward=f;
   double pace=1.,right=43.;
   const auto avoid=[&](Point other,bool player,bool yield)
   {
    const double x=other.x-w.center.x,y=other.y-w.center.y;
    const double ahead=x*f.x+y*f.y,across=y*f.x-x*f.y;
    if(ahead< -75. || ahead>205. || std::abs(across)>155.) return;
    if(player)
    {
     if(std::abs(across-43.)<85.)
      right=across>2.?std::max(-82.,across-87.):82.;
     return;
    }
    if(yield && ahead>0. && std::abs(across-(w.side.y*f.x-w.side.x*f.y))<60.)
     pace=std::min(pace,std::clamp((ahead-70.)/65.,0.,1.));
   };
   for(const auto& other:people) if(&w!=&other)
   {
    const double dot=f.x*other.forward.x+f.y*other.forward.y;
    avoid(other.at,false,dot>.97 || (dot>-.97 && &w>&other));
   }
   avoid(hero,true,false);
   const double stride=std::min(distance,dt*w.speed*pace);
   if(stride>=distance) {w.center=p;++w.next;}
   else {w.center.x+=f.x*stride; w.center.y+=f.y*stride;}
   // Slide laterally through bends instead of snapping across the street.
   const double ease=std::min(1.,dt*5.);
   w.side.x+=(-right*f.y-w.side.x)*ease;
   w.side.y+=( right*f.x-w.side.y)*ease;
   w.at={w.center.x+w.side.x,w.center.y+w.side.y};
   w.walked+=stride;
  }
  // Resolve close shoulder passes and staggered arrivals at junctions. Apply
  // corrections to the side offset only, leaving the paved route unchanged.
  for(int pass=0;pass<3;++pass)
  for(int i=0;i<WalkerCount;++i)
  {
   auto& a=people[i];
   for(int j=0;j<i;++j)
   {
    auto& b=people[j];
    const double d2=Dist2(a.at,b.at);
    if(d2>=Sq(71.)) continue;
    const double d=std::sqrt(d2);
    const double shift=(71.-d)*.5/std::max(.001,d);
    const Point push{(a.at.x-b.at.x)*shift,(a.at.y-b.at.y)*shift};
    const auto nudge=[](Walker& w,Point v)
    {
     w.side.x+=v.x;w.side.y+=v.y;
     const double r=std::sqrt(Sq(w.side.x)+Sq(w.side.y));
     if(r>82.) {w.side.x*=82./r;w.side.y*=82./r;}
     w.at={w.center.x+w.side.x,w.center.y+w.side.y};
    };
    nudge(a,push);nudge(b,{-push.x,-push.y});
   }
  }
 }
};
}
