#pragma once
#include "FrontierTownPlan.h"
#include "RavenStreets.h"
#include <array>

namespace GuildHall
{
inline constexpr int Raven=Frontier::Count,Count=Raven+1;
inline constexpr bool Valid(int index){return index>=0 && index<Count;}
struct Site
{
 Frontier::Point door,front;
 double ground;
 Frontier::Point at(double x,double y) const
 {
  return {door.x+x*front.x-y*front.y,door.y+x*front.y+y*front.x};
 }
};
// Local X points from the threshold into the street. The existing shop sign
// is on the positive Y side. Keep the doorway and its paved path open.
inline constexpr double ClerkX=270., ClerkY=-233., DeskX=350., BoardY=-424.;
inline constexpr double Step=20.;
inline Site RavenDoor{{RavenPlan::Guild.x,RavenPlan::Guild.y-590.},{0.,-1.},-20.};
inline void SetRavenDoor(Frontier::Point door,Frontier::Point outside,double ground)
{
 const auto d=Frontier::Span(door,outside);
 if(d>1. && std::isfinite(d) && std::isfinite(ground))
  RavenDoor={door,{(outside.x-door.x)/d,(outside.y-door.y)/d},ground};
}
inline Site Location(int index)
{
 if(index==Raven)return RavenDoor;
 if(!Valid(index))return {};
 // The town generator owns both the location and the facing of each hall.
 // Cache that lookup since interaction checks also run while travelling.
 static const auto sites=[]()
 {
  std::array<Site,Frontier::Count> result{};
  for(int i=0;i<Frontier::Count;++i)
   for(const auto& lot:Frontier::Borough::Plan(i).lots)
    if(lot.kind==Frontier::Borough::Guild)
    {
     const auto town=Frontier::Towns[i].center;
     const auto p=Frontier::Borough::Shift(lot.base,lot.front,Frontier::Borough::Models[lot.kind].halfDepth);
     result[i]={{town.x+p.x,town.y+p.y},lot.front,Frontier::TownZ};
     break;
    }
  return result;
 }();
 return sites[index];
}
inline Frontier::Point Marker(int index)
{
 return Valid(index)?Location(index).at(DeskX,BoardY):Frontier::Point{};
}
inline RavenPlan::Plot RavenReservation()
{
 const auto a=RavenDoor.at(178.,-598.),b=RavenDoor.at(660.,-75.);
 return {{std::min(a.x,b.x),std::min(a.y,b.y)},{std::max(a.x,b.x),std::max(a.y,b.y)}};
}
inline int DeskAt(double x,double y,double z)
{
 if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))return -1;
 for(int i=0;i<Count;++i)
 {
  const auto s=Location(i);
  if(z<s.ground-10. || z>s.ground+190.)continue;
  const double dx=x-s.door.x,dy=y-s.door.y;
  const double forward=dx*s.front.x+dy*s.front.y;
  const double side=dy*s.front.x-dx*s.front.y;
  // Only the public face of the counter and notices. Players can approach
  // from the main path without trying to stand on a single exact spot.
  if(forward>=DeskX+20. && forward<=DeskX+272. && side>=-575. && side<=8.)return i;
 }
 return -1;
}

struct Box
{
 double x,y,z,dx,dy,dz;
};
// Every solid piece of the kiosk shares this collision layout with the tests.
// The enclosed plinth behind the desk stops players walking through the clerk.
inline constexpr Box Paving{315.,-340.,Step-16.,236.,402.,32.};
inline constexpr Box Counter{DeskX,ClerkY,Step+46.,72.,156.,92.};
inline constexpr Box Panel{DeskX,BoardY,Step+114.,16.,204.,228.};
inline constexpr Box ClerkSpace{ClerkX,ClerkY,Step+50.,85.,110.,100.};
}
