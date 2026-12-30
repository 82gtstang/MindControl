#pragma once
#include <cmath>
#include <initializer_list>

// Stone stair from the inner roof to the two bridge halls. All dimensions
// are full-size, in centimetres local to the keep. +Y is the abbey side.
namespace RavenCitadel::HighStairs
{
inline constexpr double Roof=8840.,Court=12600.,Bridges=21840.;
inline constexpr int OuterRuns=4,SideRuns=10;
inline constexpr double OuterRise=(Court-Roof)/OuterRuns,SideRise=(Bridges-Court)/SideRuns;
inline constexpr double Half=200.,Gap=360.,FirstY=1420.,RunY=1880.;
inline constexpr double LastY=FirstY+OuterRuns*RunY+(OuterRuns-1)*Gap;
inline constexpr double Left=1100.,Right=3150.,Near=12350.,Far=12790.;
inline constexpr double Landing=480.,Rail=16.;
inline constexpr double Y(int i){return FirstY+i*(RunY+Gap);}
inline constexpr double Lane(int i){return i%2==0?Near:Far;}
inline constexpr double Start(int i){return i%2==0?Left:Right;}
inline constexpr double Turn(int i){return i%2==0?Right+Landing*.5:Left-Landing*.5;}

// Cut only the final ascending lane out of each receiving slab. The three
// sides overlooking each opening have continuous guards. The fourth is
// exactly flush with the top of the ramp and open over its entire width.
template<class Part,class Emit>
inline void Slab(Part p,Emit emit,unsigned ascentMask=0)
{
 using F=decltype(p.kind);
 const double z=p.z+p.dz*.5;
 // The outer return lane of each Blender staircase meets this slab
 // at X=250. Keep a 10 cm buffer on either side of the 300 cm flight.
 const unsigned incoming=z==37240.?1u:z==49560.?2u:z==61880.?4u:0u;
 if((ascentMask & incoming) && p.kind==F::Paving && p.x==0. && p.y==0.)
 {
  const double dx=p.dx*.5,dy=p.dy*.5;
  const auto panel=[&](double left,double right,double low,double high)
  {
   emit(Part{F::Paving,(left+right)*.5,(low+high)*.5,p.z,right-left,high-low,p.dz});
  };
  panel(-dx,250.,-dy,dy);
  panel(3250.,dx,-dy,dy);
  panel(250.,3250.,-dy,-2700.);
  panel(250.,3250.,-2380.,2380.);
  panel(250.,3250.,2700.,dy);
  return;
 }
 if(p.kind!=F::Paving || p.x!=0. || p.y!=0. || (z!=Court && z!=Bridges))
 {
  emit(p);
  return;
 }
 const bool first=z==Court;
 const double a=first?-Half:Left,b=first?Half:Right;
 const double c=first?Y(OuterRuns-1):Far-Half,d=first?LastY:Far+Half;
 const auto rect=[&](double x0,double x1,double y0,double y1)
 {
  emit(Part{F::Paving,(x0+x1)*.5,(y0+y1)*.5,p.z,x1-x0,y1-y0,p.dz});
 };
 rect(-p.dx*.5,a,-p.dy*.5,p.dy*.5);
 rect(b,p.dx*.5,-p.dy*.5,p.dy*.5);
 rect(a,b,-p.dy*.5,c);
 rect(a,b,d,p.dy*.5);
 const auto guard=[&](double x,double y,double dx,double dy)
 {
  emit(Part{F::Rail,x,y,z+59.,dx,dy,118.});
  emit(Part{F::Gold,x,y,z+119.,dx,dy,4.});
 };
 if(first)
 {
  for(double side:{-1.,1.})guard(side*(Half+Rail*.5),(c+d)*.5,Rail,d-c);
  guard(0.,c-Rail*.5,2.*Half+2.*Rail,Rail);
 }
 else
 {
  for(double side:{-1.,1.})guard((a+b)*.5,Far+side*(Half+Rail*.5),b-a,Rail);
  guard(b+Rail*.5,Far,Rail,2.*Half+2.*Rail);
 }
}

template<class Part,class Emit>
inline void Build(Emit emit)
{
 using F=decltype(Part::kind);
 constexpr double deg=57.29577951308232;
 const auto slab=[&](double x,double y,double z,double w,double d)
 {
  emit(Part{F::Paving,x,y,z-46.,w,d,92.});
 };
 const auto guard=[&](double x,double y,double z,double w,double d)
 {
  emit(Part{F::Rail,x,y,z+56.,w,d,120.});
 };
 const auto arrow=[&](double x,double y,double z,double angle)
 {
  // Blue stone with a gilded chevron always pointing towards the bridges.
  emit(Part{F::Cloth,x,y,z+1.,138.,154.,2.,angle});
  for(double hand:{-1.,1.})
   emit(Part{F::Gold,x-hand*26.*std::sin(angle/deg),y+hand*26.*std::cos(angle/deg),
             z+3.,87.,15.,2.,angle-hand*42.});
 };
 const auto flight=[&](double x,double y,double z,double tx,double ty,double run,double rise)
 {
  const double angle=std::atan2(ty,tx)*deg,slope=std::atan2(rise,run);
  const double midX=x+tx*run*.5,midY=y+ty*run*.5,midZ=z+rise*.5;
  const double length=std::hypot(run,rise);
  // The collision plane meets the flat landings exactly. The visible
  // limestone nosings are under 20 cm high throughout, including the turns.
  const double shift=6.*std::sin(slope);
  emit(Part{F::Ramp,midX+tx*shift,midY+ty*shift,midZ-6.*std::cos(slope),
            length,2.*Half,12.,angle,slope*deg});
  constexpr int steps=48;
  for(int n=0;n<steps;++n)
  {
   const double u=run*(n+.5)/steps;
   emit(Part{F::Tread,x+tx*u,y+ty*u,z+rise*(n+1)/steps-16.,run/steps+.5,2.*Half,32.,angle});
  }
  emit(Part{F::Trim,midX,midY,midZ-52.,length,2.*Half,62.,angle,slope*deg});
  for(double side:{-1.,1.})
  {
   const double u=midX-ty*side*(Half-Rail*.5),v=midY+tx*side*(Half-Rail*.5);
   emit(Part{F::Rail,u,v,midZ+32.,length,Rail,161.,angle,slope*deg});
   emit(Part{F::Gold,u,v,midZ+123.,length,Rail+3.,6.,angle,slope*deg});
  }
 };
 // Walk straight through the inner parapet and rise outside the old keep.
 constexpr double edge=1010.;
 slab(0.,(edge+FirstY)*.5,Roof,2.*Half,FirstY-edge);
 for(double side:{-1.,1.})guard(side*(Half-Rail*.5),(edge+FirstY)*.5,Roof,Rail,FirstY-edge);
 arrow(0.,(edge+FirstY)*.5,Roof,90.);
 for(int i=0;i<OuterRuns;++i)
 {
  const double z=Roof+i*OuterRise,y=Y(i);
  flight(0.,y,z,0.,1.,RunY,OuterRise);
  if(!i)continue;
  slab(0.,y-Gap*.5,z,2.*Half,Gap);
  // Suspend the landings from the abbey-side soffit, clear of the
  // occupied keep below. The last hanger misses the slab cut by 1.5 m.
  const double below=z-113.,soffit=Court-252.;
  emit(Part{F::Trim,0.,y-Gap*.5,below,554.,136.,48.});
  for(double side:{-1.,1.})
  {
   guard(side*(Half-Rail*.5),y-Gap*.5,z,Rail,Gap);
   const double x=side*242.;
   emit(Part{F::Rail,x,y-Gap*.5,(below+soffit)*.5,45.,45.,soffit-below});
   for(double cap:{below+41.,soffit-41.})
    emit(Part{F::Gold,x,y-Gap*.5,cap,61.,61.,31.});
  }
  arrow(0.,y-Gap*.5,z,90.);
 }
 // Continue across the throne hall floor to a pair of return lanes along
 // the outer wall. The lift and the central aisle remain on solid paving.
 // Visitors from the lift follow the side rim around the stair opening.
 for(double y:{720.,3120.,5520.,7770.,9630.})arrow(406.,y,Court,90.);
 for(double y:{LastY+240.,11190.})arrow(0.,y,Court,90.);
 arrow(0.,Near,Court,0.);
 arrow(Left-245.,Near,Court,0.);
 // Two pairs of continuous stone posts carry the return landings.
 for(double x:{Left-Landing,Right+Landing})for(double y:{Near-Half,Far+Half})
 {
  const double ceiling=Bridges-252.;
  emit(Part{F::Drum,x,y,(Court+ceiling)*.5,80.,80.,ceiling-Court});
  for(double cap:{Court+72.,ceiling-72.})
   emit(Part{F::Ring,x,y,cap,114.,114.,144.});
 }
 for(int i=0;i<SideRuns;++i)
 {
  const double z=Court+SideRise*i,sign=i%2==0?1.:-1.;
  flight(Start(i),Lane(i),z,sign,0.,Right-Left,SideRise);
  if(i+1==SideRuns)break;
  const double x=Turn(i),y=(Near+Far)*.5,top=z+SideRise;
  slab(x,y,top,Landing,Far-Near+2.*Half);
  guard(x+sign*(Landing-Rail)*.5,y,top,Rail,Far-Near+2.*Half);
  for(double side:{-1.,1.})guard(x,y+side*((Far-Near)*.5+Half-Rail*.5),top,Landing,Rail);
  arrow(x,Lane(i),top,sign*90.);
  arrow(x,Lane(i+1),top,sign>0.?180.:0.);
 }
 // Gilded chevrons lead from the last landing to the transverse aisle.
 arrow(Turn(SideRuns-1),Far,Bridges,-90.);
 arrow(Turn(SideRuns-1),11900.,Bridges,0.);

}
}
