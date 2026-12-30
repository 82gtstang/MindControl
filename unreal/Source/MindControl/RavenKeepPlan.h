#pragma once
#include "PassagePlan.h"
#include "RavenCitadelPlan.h"

// Everything here is relative to the old island keep, in cm. These are the
// same openings and collision slopes that are sampled by the route tests.
namespace RavenKeep
{
using RavenCitadel::Part;
using F=RavenCitadel::Finish;
constexpr double Storey=360.,HalfWidth=95.;
constexpr double Hinge=-1240.,Span=880.,OpenSpeed=72.;
inline bool Approach(double x,double y,double z)
{
 // Allow a running approach from the road and room to descend from the
 // keep. A hero standing higher up on the battlements leaves the gate alone.
 return x>-4100. && x<650. && std::abs(y)<740. && z>-220. && z<360.;
}

struct Run { double x,y,tx,ty,length; };
inline constexpr Run Flights[]={
 {-470.,-565.,1.,0.,800.},   // gatehouse to the mess
 {600.,-420.,0.,1.,700.},    // mess to the council chamber
 {430.,565.,-1.,0.,860.},    // council to the private quarters
 {-310.,-565.,1.,0.,550.},   // private quarters to the library
 {460.,-435.,0.,1.,935.}};  // library to the first gallery

template<class Emit>
inline void Build(Emit emit,bool upper=true,unsigned roomMask=0)
{
 using RavenCitadel::Degrees;
 const auto box=[&](F f,double x,double y,double z,double w,double d,double h,double yaw=0.,double pitch=0.)
 {
  emit(Part{f,x,y,z+h*.5,w,d,h,yaw,pitch});
 };
 const auto floor=[&](double z,double a,double b,double c,double d)
 {
  const auto tile=[&](double left,double right,double lo,double hi)
  {
   box(F::Paving,(left+right)*.5,(lo+hi)*.5,z-20.,right-left,hi-lo,20.);
  };
  tile(-750.,a,-700.,700.);
  tile(b,750.,-700.,700.);
  tile(a,b,-700.,c);
  tile(a,b,d,700.);
 };
 const auto arrow=[&](double x,double y,double z,double yaw)
 {
  box(F::Cloth,x,y,z+.3,120.,120.,1.,yaw);
  for(double sign:{-1.,1.})
   box(F::Gold,x-sign*21.*std::sin(yaw/Degrees),y+sign*21.*std::cos(yaw/Degrees),
       z+1.4,70.,13.,1.,yaw-sign*40.);
 };
 // The landing overlaps the drawbridge hinge at the inner moat bank.
 box(F::Stone,-1010.,0.,-20.,500.,540.,34.);
 // Keep the old cellar cutout free, including when its seal is blasted.
 floor(0.,PassagePlan::StairX-PassagePlan::StairWidth*.5,PassagePlan::StairX+PassagePlan::StairWidth*.5,
       PassagePlan::StairTop,PassagePlan::StairBottom);
 for(int level=0;level<5;++level)
 {
  const double z=level*Storey;
  for(double side:{-1.,1.})
  {
   // The furnished storey carries its own two open stone arcades.
   // Keep the solid outside walls on an older, unfurnished fallback.
   if(roomMask & (1u<<level))
    box(F::Stone,0.,side*700.,z+294.,1500.,40.,46.);
   else if(level==0) box(F::Stone,0.,side*700.,z,1500.,40.,340.);
   else
   {
    for(double x:{-540.,0.,540.}) box(F::Stone,x,side*700.,z,x==0.?400.:420.,40.,340.);
    for(double x:{-270.,270.})
    {
     box(F::Stone,x,side*700.,z,150.,40.,124.);
     box(F::Stone,x,side*700.,z+242.,150.,40.,98.);
     box(F::Trim,x,side*705.,z+116.,190.,65.,18.);
    }
   }
   if(level==0 && side<0.)
   {
    for(double s:{-1.,1.}) box(F::Stone,-750.,s*420.,z,45.,560.,340.);
    box(F::Stone,-750.,0.,z+230.,45.,280.,110.);
   }
   else box(F::Stone,side*750.,0.,z,45.,1400.,340.);
   box(F::Stone,side*750.,0.,z+336.,65.,1400.,28.);
  }
  if(level==4 && !upper) break;
  const auto& f=Flights[level];
  const double mx=f.x+f.tx*f.length*.5,my=f.y+f.ty*f.length*.5;
  const double yaw=std::atan2(f.ty,f.tx)*Degrees,pitch=std::atan2(Storey,f.length);
  const double length=std::hypot(Storey,f.length);
  if(level<4)
  {
   const double rx=f.tx!=0.?f.length*.5:HalfWidth,ry=f.ty!=0.?f.length*.5:HalfWidth;
   floor(z+Storey,mx-rx,mx+rx,my-ry,my+ry);
   // Protect the low end and sides of the incoming opening only. The
   // fourth edge must stay completely open for the turn to the next run.
   box(F::Rail,f.x-f.tx*8.,f.y-f.ty*8.,z+Storey,16.,2.*HalfWidth+32.,110.,yaw);
  }
  for(double side:{-1.,1.})
  {
   const double x=mx-side*f.ty*(HalfWidth+8.),y=my+side*f.tx*(HalfWidth+8.);
   box(F::Stone,x,y,z,f.length,16.,Storey,yaw);
   if(level<4)
   {
    box(F::Rail,x,y,z+Storey,f.length,16.,110.,yaw);
    box(F::Oak,x,y,z+Storey+110.,f.length,19.,6.,yaw);
   }
   box(F::Gold,x,y,z+Storey*.5+86.,length,20.,6.,yaw,pitch*Degrees);
  }
  box(F::Stone,f.x+f.tx*(f.length-10.),f.y+f.ty*(f.length-10.),z,20.,2.*HalfWidth,320.,yaw);
  const auto slope=[&](double offset,double run,double base,double climb,int steps)
  {
   const double angle=std::atan2(climb,run),mid=offset+run*.5+6.*std::sin(angle);
   emit(Part{F::Ramp,f.x+f.tx*mid,f.y+f.ty*mid,z+base+climb*.5-6.*std::cos(angle),
             std::hypot(climb,run),2.*HalfWidth,12.,yaw,angle*Degrees});
   for(int step=0;step<steps;++step)
   {
    const double t=offset+run*(step+.5)/steps,h=base+climb*(step+1)/steps;
    box(F::Tread,f.x+f.tx*t,f.y+f.ty*t,z,run/steps+.5,2.*HalfWidth,h,yaw);
   }
  };
  // Ease onto the library landing. Its run is shorter to clear the vault.
  if(level==3)
  {
   slope(0.,f.length-60.,0.,Storey-22.,19);
   slope(f.length-60.,60.,Storey-22.,22.,1);
  }
  else slope(0.,f.length,0.,Storey,20);
  arrow(f.x-f.tx*120.,f.y-f.ty*120.,z,yaw);
 }

 // Guide the long turn through the private gallery and the two open
 // turns where the returning stair is around a corner.
 arrow(458.,-565.,Storey,0.);
 arrow(600.,405.,2.*Storey,90.);
 arrow(-583.,528.,3.*Storey,-90.);
 arrow(-583.,112.,3.*Storey,-90.);
 arrow(-583.,-386.,3.*Storey,-90.);
 arrow(-581.,-565.,3.*Storey,0.);
 // Broad, framed doorways separate the rooms. Lintels never drop below
 // 2.4 m. The doors along a passage can face either direction.
 const auto wall=[&](int level,bool vertical,double at,double from,double to,double door)
 {
  const double z=level*Storey;
  const auto part=[&](F kind,double u,double w,double thick,double bottom,double h)
  {
   box(kind,vertical?at:u,vertical?u:at,z+bottom,w,thick,h,vertical?90.:0.);
  };
  const double left=door-105.,right=door+105.;
  part(F::Stone,(from+left)*.5,left-from,30.,0.,340.);
  part(F::Stone,(right+to)*.5,to-right,30.,0.,340.);
  part(F::Stone,door,210.,30.,260.,80.);
  for(double s:{-1.,1.})
  {
   part(F::Trim,door+s*111.,24.,46.,0.,254.);
   part(F::Trim,door+s*111.,44.,53.,222.,26.);
  }
  part(F::Oak,door,272.,48.,248.,18.);
  part(F::Gold,door,24.,50.,241.,36.);
 };
 const auto table=[&](int level,double x,double y,double w,double d,bool map)
 {
  const double z=level*Storey;
  for(double a:{-1.,1.}) for(double b:{-1.,1.})
   box(F::Oak,x+a*(w*.5-12.),y+b*(d*.5-12.),z,17.,17.,76.);
  box(F::Oak,x,y,z+76.,w,d,11.);
  if(map)
  {
   box(F::Linen,x,y,z+87.,w*.75,d*.76,2.);
   for(double side:{-1.,1.}) box(F::Gold,x+side*w*.35,y,z+89.,5.,d*.8,5.);
   box(F::Cloth,x,y,z+89.,w*.47,5.,2.,15.);
   for(double a:{-1.,0.,1.}) box(F::Gold,x+a*40.,y+a*11.,z+91.,10.,10.,14.);
  }
  else for(double side:{-1.,1.})
  {
   box(F::Oak,x,y+side*(d*.5+43.),z,w-24.,31.,46.);
   for(double a:{-.3,0.,.3}) box(F::Trim,x+a*w,y+side*d*.3,z+87.,26.,22.,4.);
  }
 };
 const auto books=[&](int level,double x,double y)
 {
  const double z=level*Storey;
  box(F::Oak,x,y,z,193.,41.,226.);
  for(int row=0;row<4;++row)
  {
   box(F::Timber,x,y+21.,z+12.+row*54.,185.,22.,7.);
   for(int n=0;n<9;++n)
    box(n%3==row%3?F::Cloth:F::Leather,x-80.+n*20.,y+28.,z+19.+row*54.,17.,13.,32.+(n+row)%3*5.);
  }
 };

 if(!(roomMask & 1u))
 {
  // Gate passage, armoury and guard office. The centre stays open to the
  // lift. A separate aisle from the threshold leads to the first stair.
  wall(0,false,-191.,-437.,728.,128.);
  wall(0,false,218.,-256.,728.,230.);
  wall(0,true,-437.,-454.,-191.,-323.);
  for(double x:{-280.,-187.,-94.,-1.})
  {
   box(F::Oak,x,-402.,0.,73.,54.,43.);
   box(F::Trim,x,-401.,43.,12.,10.,135.);
   box(F::Gold,x,-401.,171.,54.,14.,9.);
   box(F::Timber,x,-401.,180.,15.,14.,33.);
  }
  table(0,468.,486.,228.,112.,true);
  box(F::Cloth,-400.,0.,.2,410.,91.,1.);
  arrow(-600.,-119.,0.,-90.);
 }
 if(!(roomMask & 2u))
 {
  // Refectory with a serving arch into a separate pantry.
  wall(1,true,74.,-452.,681.,178.);
  table(1,-323.,-94.,394.,137.,false);
  box(F::Oak,245.,-244.,Storey,211.,86.,94.);
  for(double x:{173.,245.,317.})
  {
   box(F::Timber,x,-244.,Storey+94.,66.,57.,67.);
   box(F::Gold,x,-244.,Storey+146.,68.,59.,6.);
  }
 }
 if(!(roomMask & 4u))
 {
  // War room, with the map visible from the door, and a records room.
  wall(2,false,-128.,-728.,497.,-80.);
  wall(2,true,-241.,-680.,-128.,-380.);
  table(2,-345.,178.,310.,137.,true);
  books(2,-479.,-647.);
  box(F::Cloth,234.,-656.,2.*Storey+46.,144.,9.,233.);
  box(F::Gold,234.,-649.,2.*Storey+98.,23.,8.,129.);
 }
 if(!(roomMask & 8u))
 {
  // A private chamber and a sitting room off a through gallery. The
  // gallery runs along the west windows, clear between the two stair ends.
  wall(3,true,-441.,-451.,451.,-185.);
  wall(3,false,22.,-441.,728.,208.);
  box(F::Oak,535.,-231.,3.*Storey,148.,252.,48.);
  box(F::Linen,535.,-231.,3.*Storey+48.,144.,247.,21.);
  box(F::Cloth,535.,-184.,3.*Storey+69.,146.,157.,8.);
  box(F::Oak,535.,-364.,3.*Storey+48.,158.,23.,105.);
  for(double a:{-1.,1.})for(double b:{-1.,1.})
   box(F::Oak,535.+a*76.,-231.+b*126.,3.*Storey,14.,14.,217.);
  box(F::Cloth,535.,-231.,3.*Storey+217.,172.,273.,15.);
  table(3,-169.,270.,183.,108.,true);
 }
 if(!(roomMask & 16u))
 {
  // The archive opens into the reading room. The original moving shelf
  // has its entire travel from y=-100 to +275 and an open approach.
  box(F::Stone,-380.,-490.,4.*Storey,40.,420.,340.);
  box(F::Stone,-380.,390.,4.*Storey,40.,620.,340.);
  box(F::Stone,-380.,-100.,4.*Storey+260.,40.,360.,80.);
  wall(4,false,174.,-360.,355.,85.);
  books(4,-147.,-411.);
  table(4,-157.,456.,187.,104.,true);
 }

}
}
