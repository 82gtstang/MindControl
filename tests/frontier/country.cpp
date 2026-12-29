#include "FrontierCountryPlan.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace Frontier;
using namespace Frontier::Country;

void alignment()
{
 // Both triangle halves, the shared diagonal, and the last grid cell.
 const auto sample=[](int i)
 {
  assert(i>=0 && i<(Cells+1)*(Cells+1));
  return double((i%(Cells+1))*(i/(Cells+1)));
 };
 assert(Floor(Step*.4,Step*.5,sample)==0.);
 assert(Floor(Step*.5,Step*.5,sample)==0.);
 assert(Floor(Step*.5,Step*.75,sample)==.25);
 assert(Floor(Tile-Step*.5,Tile-Step*.5,sample)==double(Cells*(Cells-1)));
}

void inspect()
{
 int houses[3]{};
 int fields=0,mills=0,ruins=0,heaths=0,pines=0,rocks=0;
 for(int ix=int(std::floor(MinX/Tile));ix*Tile<MaxX;++ix)
  for(int iy=int(std::floor(MinY/Tile));iy*Tile<MaxY;++iy)
  {
   const Plan layout(ix,iy);
   assert(layout.used>=0 && layout.used<=int(layout.verge.size()));
   if(!layout.used && layout.holding.kind==Kind::Empty) continue;
   assert(!Central(ix,iy));
   const auto test=[&](Site s)
   {
    switch(s.kind)
    {
     case Kind::Field:++fields;break;
     case Kind::Windmill:++mills;break;
     case Kind::Abbey:++ruins;break;
     case Kind::Homestead:++houses[CottageStyle(ix,iy)];break;
     case Kind::Pines:++pines;break;
     case Kind::Tor:++rocks;break;
     case Kind::Heath:++heaths;break;
     case Kind::Empty:return;
    }
    assert(layout.Reserve(s.at));
    assert(Span(s.at,Castles[0])>s.radius()+12500.);
    assert(Span(s.at,Castles[1])>s.radius()+12500.);
    assert(std::abs(s.at.x-(ix+.5)*Tile)+s.radius()<Tile*.5);
    assert(std::abs(s.at.y-(iy+.5)*Tile)+s.radius()<Tile*.5);
    for(int k=0;k<24;++k)
    {
     const double a=k*std::acos(-1.)/12.;
     const Point p{s.at.x+std::cos(a)*s.radius(),s.at.y+std::sin(a)*s.radius()};
     assert(TrailDistance(p)>625.);
     assert(TownRange(p)>TownRadius);
     assert(ChannelDistance(p)>WaterWidth(p)+1200.);
     assert(CoastDistance(p)<-500.);
     assert(Elevation(p)>Sea);
    }
   };
   test(layout.holding);
   for(int j=0;j<layout.used;++j)
   {
    const auto& site=layout.verge[j];
    test(site);
    if(layout.holding.kind!=Kind::Empty)
     assert(Span(site.at,layout.holding.at)>site.radius()+layout.holding.radius());
    for(int i=0;i<j;++i)
     assert(Span(site.at,layout.verge[i].at)>site.radius()+layout.verge[i].radius());
   }
  }
 std::cout<<"Roadside scenery: "<<fields<<" fields, "<<mills<<" windmills, "<<ruins
          <<" abbey, "<<houses[0]+houses[1]+houses[2]<<" homes, "<<heaths<<" heather beds, "<<pines<<" pine stands and "<<rocks<<" outcrops\n";
 assert(ruins==1 && houses[0] && houses[1] && houses[2]);
 assert(fields && mills && heaths && pines && rocks);
}
}

int main()
{
 alignment();
 inspect();
}
