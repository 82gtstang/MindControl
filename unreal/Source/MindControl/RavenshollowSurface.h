#pragma once
#include "RavenshollowPlan.h"
#include <array>

// A single lattice continues the canal through the harbor. The extra columns
// have signed UVs so wave phase remains continuous across the mouth.
namespace RavenSurface
{
inline constexpr int Rows=568, Columns=32;
inline constexpr double Width=1240.;
inline constexpr double Step=(RavenPlan::RiverEast-RavenPlan::RiverWest)/Rows;
inline constexpr double Footprint=1.05; // old 3990 x 3570 cm harbor radii

inline double Offshore(double radius)
{
 // Keep the inner bank calm, then build to full swell over 17-19 m.
 // Quintic easing matches both slope and curvature at the two ends.
 if(radius>=.95) return 0.;
 if(radius<=.45) return 1.;
 const double t=(.95-radius)*2.;
 return t*t*t*(10.+t*(6.*t-15.));
}

inline double BridgeLight(double y)
{
 for(double crossing:RavenPlan::Bridges)
 {
  const double edge=crossing==0.?325.:235.;
  const double t=(std::abs(y-crossing)-edge+40.)/140.;
  if(t<=0.) return 0.;
  if(t<1.) return t*t*(3.-2.*t);
 }
 return 1.;
}

// Emit each vertex once, including those shared by harbor and canal cells.
// Only two rows of indices are needed. No mesh or CPU updates during play.
template<class AddVertex,class AddTriangle>
void Build(AddVertex vertex,AddTriangle triangle)
{
 // Conservative search box for the ellipse relative to the bending canal.
 constexpr int First=-5*Columns, End=2*Columns;
 constexpr int South=-104, North=88; // -14000 to -6800 cm, enclosing the harbor
 std::array<int,End-First+1> indices[2];
 indices[0].fill(-1);
 for(int i=South;i<Rows;++i)
 {
  const double y=RavenPlan::RiverWest+i*Step;
  const bool harbor=i<North;
  const double middle=RavenPlan::Canal(y+.5*Step);
  auto& low=indices[(i-South)%2];
  auto& high=indices[(i-South+1)%2];
  high.fill(-1);
  auto corner=[&](auto& row,int col,double v)
  {
   int& index=row[col-First];
   if(index<0)
   {
    const double u=double(col)/Columns;
    const double x=RavenPlan::Canal(v)+(u-.5)*Width;
    const double radius=std::sqrt(RavenPlan::Harbor2({x,v}));
    index=vertex(x,v,u,(v-RavenPlan::RiverWest)/1000.,Offshore(radius),BridgeLight(v));
   }
   return index;
  };
  for(int j=harbor?First:0;j<(harbor?End:Columns);++j)
  {
   const bool canal=i>=0 && j>=0 && j<Columns;
   if(!canal)
   {
    const double x=middle+((j+.5)/Columns-.5)*Width;
    if(RavenPlan::Harbor2({x,y+.5*Step})>Footprint*Footprint) continue;
   }
   const int a=corner(low,j,y), b=corner(low,j+1,y);
   const int c=corner(high,j,y+Step), d=corner(high,j+1,y+Step);
   triangle(a,c,b);
   triangle(b,c,d);
  }
 }
}
}
