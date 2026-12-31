#pragma once
#include <cmath>

// Dimensions in world centimetres, shared by the sealed panels, collision
// openings and the masonry that remains after a blast.
namespace PassagePlan
{
 inline constexpr double Width=504., Course=44.;
 inline constexpr int Rows=9;
 inline constexpr double Height=Rows*Course;
 inline constexpr double Thickness=50.;
 inline constexpr double StairX=-500., StairTop=60., StairBottom=560.;
 inline constexpr double StairWidth=340., Run=StairBottom-StairTop, Drop=360.;
 inline constexpr double StairY=(StairTop+StairBottom)*.5;

 // Interior half-width of a broken course. Keep at least 3.4 m clear for
 // the first seven courses; the shattered crown closes above the player.
 inline constexpr double Edge(int row,int side,int id)
 {
  constexpr int intrusions[Rows]={64,28,45,17,30,24,53,91,156};
  return Width*.5-intrusions[row]-(id*7+row*13+(side>0?11:0))%17;
 }

 // Check the height of the player's feet above the keep, or the height
 // above the dungeon threshold. Avoid opening the keep from another level.
 inline bool InReach(bool floor,double dx,double dy,double feet)
 {
  const double along=floor?dy:dx;
  const double across=floor?dx:dy;
  const double half=floor?Run*.5:Thickness*.5;
  return feet>=-45. && feet<=130. && std::abs(along)<=half+225. &&
         std::abs(across)<=(floor?StairWidth*.5:Width*.5)+75.;
 }

 // Run the same game clock for the braided cord, detonation and co-op.
 inline constexpr double FuseSeconds=3., SootSeconds=9.;
 inline constexpr int TimedPassage=32; // IDs 0..30 still mean an instant shove.
 inline double WickLeft(double age)
 {
  return age<=0. ? 1. : age>=FuseSeconds ? 0. : 1.-age/FuseSeconds;
 }
 inline double Soot(double age)
 {
  if(age<0. || age>=SootSeconds)return 0.;
  if(age<2.)return 1.;
  const double t=(age-2.)/(SootSeconds-2.);
  return 1.-t*t*(3.-2.*t);
 }

 // Ballistic motion under gravity, followed by one damped bounce and rest.
 // Horizontal drag after impact keeps the fragments near the breach.
 struct Flight {double seconds,z;};
 inline Flight Shard(double t,double z,double launch)
 {
  constexpr double g=980.;
  const double impact=std::sqrt(launch*launch+2.*g*z);
  const double hit=(launch+impact)/g;
  if(t<hit)return {t,z+launch*t-.5*g*t*t};
  const double bounce=.28*impact;
  const double stop=2.*bounce/g;
  const double dt=t-hit;
  if(dt>=stop)return {hit+.32*stop,0.};
  return {hit+.32*dt,dt*(bounce-.5*g*dt)};
 }
}
