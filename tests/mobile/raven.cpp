#include "RavenTravel.h"
#include "RavenCavePlan.h"
#include "RavenPrisonPlan.h"
#include "RavenMouth.h"
#include "TravelMapLayout.h"
#include <cassert>
#include <iostream>

int main()
{
 using namespace RavenTravel;
 // Ride to all pads, including the return from the prison cellar.
 for(int i=0;i<Count;++i)
 {
  const auto& p=RavenCitadel::LiftStops[i];
  assert(AtLift(p.x,p.y,p.z+6.)==i);
  assert(AtLift(p.x+186.,p.y,p.z)==-1);
  assert(AtLift(p.x,p.y,p.z+68.)==-1);
  assert(HighChart(p.x,p.y,p.z+96.)==(p.z>=12600.));
 }
 // The central lift leads through the west door at both scales.
 // Each alternate entrance has its own turn and actual outer landing.
 using Guide=BridgeGuide;
 const auto center=RavenPlan::Castle;
 for(const auto& stop:RavenCitadel::LiftStops)
 {
  if(stop.z>=0.)assert(KeepChart(stop.x,stop.y,stop.z+96.) || HighChart(stop.x,stop.y,stop.z+96.));
  const Guide here(center,stop.z+6.);
  if(stop.z!=RavenCitadel::Inner::Walk && stop.z!=RavenCitadel::Walk)
  {
   assert(here.step==Guide::Lift);
   continue;
  }
  assert(here.step==Guide::Door && here.index==0 && here.target.y<0.);
  assert(here.count()==(here.high?4:2));
  for(int i=0;i<here.count();++i)
  {
   const auto& span=here.link(i);
   const double terrace=span.b.y<0.?-here.terrace():here.terrace();
   assert(Guide({center.x,terrace},stop.z).step==Guide::Turn);
   const Guide turn({span.b.x,terrace},stop.z),gate(span.b,stop.z),outer(span.a,stop.z);
   assert(turn.step==Guide::Entry && turn.index==i && RavenPlan::Dist2(turn.target,span.b)<.01);
   assert(gate.step==Guide::Span && gate.index==i && RavenPlan::Dist2(gate.target,span.a)<.01);
   assert(outer.step==Guide::Outer && outer.index==i);
   // A nearby wing's landing must never steal the marker mid-crossing.
   assert(span.a.x==span.b.x);
   for(double offset:{-75.,0.,75.})
    for(int sample=0;sample<=1000;++sample)
    {
     const double y=span.b.y+(span.a.y-span.b.y)*sample/1000.;
     const Guide crossing({span.b.x+offset,y},stop.z);
     assert(crossing.index==i);
     assert(crossing.step==Guide::Span || crossing.step==Guide::Outer);
     assert(RavenPlan::Dist2(crossing.target,span.a)<.01);
    }
  }
  Guide route=here;
  for(int step=0;step<4;++step)
  {
   route=Guide(route.target,stop.z);
   assert(route.index==0);
  }
  assert(route.step==Guide::Outer);
 }
 // The streets under the ward retain their regular town compass.
 for(auto p:RavenCitadel::Inner::Ward)
 {
  assert(!KeepChart(p.x,p.y,96.));
  assert(KeepChart(p.x,p.y,RavenCitadel::Inner::Walk+96.));
 }
 namespace S=RavenCitadel::HighStairs;
 for(int i=0;i<S::OuterRuns;++i)
 {
  const double feet=S::Roof+(i+.5)*S::OuterRise;
  const double y=S::Y(i)+S::RunY*.5;
  assert(KeepChart(center.x,y,feet+96.));
  assert(Guide({center.x,y},feet).step==Guide::HighFlight);
 }
 for(int i=0;i<S::SideRuns;++i)
  assert(Guide({center.x+(S::Left+S::Right)*.5,S::Lane(i)},S::Court+(i+.5)*S::SideRise).step==Guide::HighFlight);
 // The best line to the nearest entrance crosses an open stairwell.
 // Exit at the landing first, then follow the stone aisle.
 const Guide landing({center.x+S::Left,S::Far},S::Bridges);
 assert(landing.step==Guide::StairExit && landing.target.x<center.x+S::Left);
 const Guide turn(landing.target,S::Bridges);
 assert(turn.step==Guide::StairExit && turn.target.y<landing.target.y);
 assert(Guide(turn.target,S::Bridges).step==Guide::Turn);
 int layouts=0;
 for(double h:{360.,480.,720.,900.,1080.,1812.,1968.})
  for(int ratio=100;ratio<=250;++ratio)
  {
   const double w=h*ratio/100.;
   Panel ui(w,h);
   for(int i=0;i<=Count;++i)
   {
    const auto box=i==Count?ui.close():ui.row(i);
    assert(box.x>=0. && box.y>=0. && box.x+box.w<w && box.y+box.h<h && box.h>29.);
    for(double u:{.01,.5,.99})
     for(double v:{.01,.5,.99})
      assert(ui.choice(box.x+u*box.w,box.y+v*box.h)==i);
    assert(ui.choice(box.x-.5,box.y+.5*box.h)==-1);
   }
   const FCryptHudLayout hud(w,h);
   for(double y:{0.,-38000.,78000.})
   {
    TravelMap::Layout screen(hud,-8500.,y,false,true);
    assert(screen.target(hud.MapOrigin+hud.MapSize*.5)==TravelMap::Page::Town);
    assert(screen.onSheet(TravelMap::Page::Town,screen.atlasCenter));
    assert(screen.atlasScale>0.);
   }
   ++layouts;
  }
 // Walk through the gate, reload the cell and open the loose stone
 // from inside with no inventory requirement. Re-entry works both ways.
 Cell c;
 const auto move=[&](double y)
 {
  return c.update(RavenPrison::InCell(0.,y,RavenPrison::Floor),
                  RavenPrison::Trigger(0.,y,RavenPrison::Floor));
 };
 assert(!move(-1810.) && !c.locked);
 assert(!move(-1960.) && !c.locked);
 assert(move(-2070.) && c.locked);
 assert(!c.push(RavenPrison::NearStone(0.,-2070.,RavenPrison::Floor)));
 const auto saved=c;
 assert(move(200.) && !c.locked);
 c=saved;
 assert(!move(-2430.) && c.locked && !c.opened);
 assert(c.push(RavenPrison::NearStone(0.,-2430.,RavenPrison::Floor)));
 assert(!c.push(true) && c.opened);
 assert(move(-2720.) && !c.locked);
 assert(!move(-2350.) && c.opened && !c.locked);
 assert(RavenCave::StartY==RavenPrison::CaveY);
 assert(RavenCave::FloorZ(RavenCave::StartY)==RavenPrison::CaveFloor);
 assert(RavenCave::ExitY==RavenMouth::End);
 for(double x=-299.;x<300.;x+=2.)
 {
  assert(RavenMouth::Grade(x,RavenMouth::End,-300.)==RavenCave::ExitZ);
  assert(RavenMouth::Cut(x,RavenMouth::Lip));
  assert(!RavenMouth::Cut(x,RavenMouth::End-1.));
 }
 for(double y=RavenMouth::End;y<=RavenMouth::Start;y+=1.)
 {
  assert(RavenMouth::Grade(300.,y,-80.)>=RavenCave::FloorZ(y));
  assert(RavenMouth::Grade(-300.,y,850.)==RavenMouth::Bank(y));
 }
 std::cout<<Count<<" lift stops and both charts passed "<<layouts<<" layouts. Cell locking, escape, return and terrain seams passed.\n";
}
