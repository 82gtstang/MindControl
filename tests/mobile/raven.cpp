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
