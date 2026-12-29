#pragma once
#include "RavenshollowPlan.h"
#include <initializer_list>

// World positions for the ward circuit. Everything emitted by Build is local
// to the original keep in centimetres, including the landing at the old roof.
namespace RavenCitadel
{
using RavenPlan::Point;
inline constexpr Point Ward[]={
 RavenPlan::WestWall[7],RavenPlan::WestWall[8],RavenPlan::WestWall[9],
 RavenPlan::WestWall[10],RavenPlan::WestWall[11],RavenPlan::EastWall[11],
 RavenPlan::EastWall[10],RavenPlan::EastWall[9],RavenPlan::EastWall[8],RavenPlan::EastWall[7]};
struct Link { Point a,b; };
inline constexpr Link Links[]={{Ward[2],{Ward[2].x,-2050.}},{Ward[6],{Ward[6].x,2050.}}};
inline constexpr double First=1800.,Rise=440.,Walk=First+3*Rise,Lookout=First+16*Rise;
inline constexpr double Degrees=57.29577951308232;
inline constexpr double FlightX(int step) {return step%2==0?635.:460.;}
inline constexpr int FlightSign(int step) {return step%2==0?-1:1;}
struct Tier { int from,to;double x,y; };
inline constexpr Tier Halls[]={{0,3,2120.,2050.},{3,8,1540.,1450.},{8,12,1290.,1230.},{12,16,1050.,1010.}};

enum class Finish { Stone, Paving, Drum, Rail, Ramp, Trim, Tread, Ring, Slate, Cloth, Gold, Count };
inline constexpr bool Solid(Finish kind) {return kind<=Finish::Ramp;}
struct Part
{
 Finish kind;
 double x,y,z,dx,dy,dz,yaw=0.,pitch=0.;
};

template<class Emit>
inline void Build(Emit emit)
{
 using F=Finish;
 const auto piece=[&](F kind,double x,double y,double bottom,double top,double dx,double dy,double yaw=0.,double pitch=0.)
 {
  emit(Part{kind,x,y,(bottom+top)*.5,dx,dy,top-bottom,yaw,pitch});
 };
 // The outer bailey grows from the existing ten watchtowers. No new
 // ground-level footprint crosses a road, a garden, or the dungeon ramp.
 constexpr int nodes=sizeof(Ward)/sizeof(Ward[0]);
 // Mitre the inner rails at forks. A fixed setback intrudes into the
 // neighbouring walkway where the two bridges meet the curved curtain.
 const auto railEnd=[](int node,double dx,double dy,double side)
 {
  if(node<0) return 0.;
  double inset=320.;
  const auto meet=[&](Point other)
  {
   const double x=other.x-Ward[node].x,y=other.y-Ward[node].y;
   const double cross=side*(dx*y-dy*x);
   if(cross<.01) return;
   const double join=204.*(std::hypot(x,y)+dx*x+dy*y)/cross;
   if(join>inset) inset=join;
  };
  if(node>0) meet(Ward[node-1]);
  if(node+1<nodes) meet(Ward[node+1]);
  for(auto link:Links) if(link.a.x==Ward[node].x && link.a.y==Ward[node].y) meet(link.b);
  return inset;
 };
 const auto rampart=[&](int first,Point end,int last)
 {
  const bool bridge=last<0;
  const Point start=Ward[first];
  const double length=std::sqrt(RavenPlan::Dist2(start,end));
  const double tx=(end.x-start.x)/length,ty=(end.y-start.y)/length;
  const double yaw=std::atan2(ty,tx)*Degrees;
  const auto along=[&](F kind,double distance,double offset,double bottom,double top,double size,double width)
  {
   piece(kind,start.x-RavenPlan::Castle.x+tx*distance-ty*offset,
         start.y-RavenPlan::Castle.y+ty*distance+tx*offset,bottom,top,size,width,yaw);
  };
  along(F::Paving,length*.5,0,Walk-116.,Walk,length,452.);
  // The two great arches clear the roofs between the keep and the curtain.
  // The smaller bays spring directly from the old curtain wall.
  constexpr int stones=18;
  for(int i=0;i<stones;++i)
  {
   const double t=(i+.5)/stones,u=2.*t-1.;
   const double underside=Walk-190.-(bridge?1050.:1730.)*u*u;
   along(F::Trim,t*length,0,underside,Walk-112.,length/stones+1.,419.);
  }
  for(double side:{-1.,1.})
  {
   const double beginRail=railEnd(first,tx,ty,side);
   const double endRail=length-railEnd(last,-tx,-ty,-side);
   along(F::Rail,(endRail+beginRail)*.5,side*204.,Walk-2.,Walk+110.,endRail-beginRail,44.);
   along(F::Trim,length*.5,side*216.,Walk-86.,Walk-45.,length,48.);
   const int teeth=int((endRail-beginRail)/265.);
   for(int i=0;i<teeth;++i)
    along(F::Trim,beginRail+(i+.5)*(endRail-beginRail)/teeth,side*204.,Walk+110.,Walk+186.,128.,58.);
  }
 };
 for(int i=0;i<nodes;++i)
 {
  const Point p=Ward[i];
  const double x=p.x-RavenPlan::Castle.x,y=p.y-RavenPlan::Castle.y;
  if(i) rampart(i-1,p,i);
  piece(F::Drum,x,y,900.,Walk-243.,550.,550.);
  piece(F::Drum,x,y,Walk-243.,Walk,814.,814.);
  for(double z:{1150.,1680.,2180.,2650.,Walk-300.,Walk-255.})
   piece(F::Ring,x,y,z,z+48.,z>2700.?655.:598.,z>2700.?655.:598.);
  // Keep each junction open in the directions of its connecting walks.
  for(int sector=0;sector<16;++sector)
  {
   const double yaw=22.5*sector,dx=std::cos(yaw/Degrees),dy=std::sin(yaw/Degrees);
   const auto exitTo=[&](Point target)
   {
    return (target.x-p.x)*dx+(target.y-p.y)*dy>.81*std::sqrt(RavenPlan::Dist2(p,target));
   };
   if((i>0 && exitTo(Ward[i-1])) || (i+1<nodes && exitTo(Ward[i+1])) ||
      (i==2 && exitTo(Links[0].b)) || (i==6 && exitTo(Links[1].b))) continue;
   piece(F::Rail,x+dx*385.,y+dy*385.,Walk-1.,Walk+110.,49.,155.,yaw);
   if(sector%2==0) piece(F::Trim,x+dx*385.,y+dy*385.,Walk+110.,Walk+198.,60.,120.,yaw);
  }
  // Raven standards face the visiting road at the eastern gate.
  const double side=(i==4 || i==5)?1.:-1.;
  piece(F::Cloth,x+side*278.,y,1790.,2510.,15.,186.);
  piece(F::Gold,x+side*287.,y,2350.,2390.,8.,188.);
  piece(F::Gold,x+side*287.,y,1970.,2420.,8.,28.);
 }
 rampart(2,Links[0].b,-1);
 rampart(6,Links[1].b,-1);
 // A covered gatehouse rises directly over the road to Gravehollow.
 const double gateX=Ward[4].x-RavenPlan::Castle.x,gateY=(Ward[4].y+Ward[5].y)*.5;
 for(double side:{-1.,1.})
 {
  for(double end:{-1.,1.})
  {
   piece(F::Stone,gateX+side*245.,gateY+end*505.,Walk-95.,Walk+514.,154.,173.);
   piece(F::Trim,gateX+side*245.,gateY+end*505.,Walk+403.,Walk+474.,183.,201.);
  }
  piece(F::Stone,gateX,gateY+side*505.,Walk+429.,Walk+606.,635.,172.);
  piece(F::Trim,gateX,gateY+side*505.,Walk-122.,Walk-45.,680.,197.);
  piece(F::Cloth,gateX+side*172.,gateY,Walk+687.,Walk+749.,492.,1260.,0.,-side*42.);
 }
 piece(F::Gold,gateX,gateY,Walk+898.,Walk+938.,56.,1280.);
 piece(F::Paving,gateX,gateY,Walk+498.,Walk+578.,657.,1200.);

 // Broad corbels and flying ribs spring from the four original corner
 // towers. Leave the west drawbridge, guards and courtyard open below.
 for(double sx:{-1.,1.}) for(double sy:{-1.,1.})
 {
  for(int i=0;i<8;++i)
  {
   const double width=416.+101.*i;
   piece(F::Stone,sx*(1200.+42.*i),sy*(1200.+34.*i),920.+i*106.,1032.+i*106.,width,width);
  }
  piece(F::Trim,sx*1215.,sy*645.,1300.,1510.,1530.,316.,sy*90.,-20.);
  piece(F::Trim,sx*645.,sy*1215.,1300.,1510.,1530.,316.,0.,-sx*20.);
 }
 // A full floor for each hall, with smaller intermediate galleries
 // overlooking it. Every slab has a real opening for both stair lanes.
 const auto floor=[&](int level,double left,double right,double half)
 {
  const double z=First+Rise*level;
  piece(F::Paving,(370.+left)*.5,0,z-36.,z,370.-left,2.*half);
  piece(F::Paving,(740.+right)*.5,0,z-36.,z,right-740.,2.*half);
  for(double side:{-1.,1.})
  {
   piece(F::Paving,555.,side*(half+500.)*.5,z-36.,z,370.,half-500.);
   piece(F::Rail,side<0?371.:739.,0,z,z+112.,12.,920.);
  }
  if(level==16)
  {
   // Only the left lane arrives on the roof.
   piece(F::Paving,643.,0,z-36.,z,194.,1000.);
   piece(F::Rail,550.,0,z,z+112.,12.,980.);
   piece(F::Rail,460.,-494.,z,z+112.,186.,12.);
  }
 };
 for(int level=0;level<16;++level)
 {
  const double x=FlightX(level),dir=FlightSign(level),z=First+level*Rise;
  const double incline=std::atan2(Rise,1000.),length=std::hypot(Rise,1000.);
  // Local up after pitch and yaw is (-sin(theta)*forward,cos(theta)).
  // Offset half the ramp thickness so its top joins both floors flush.
  emit(Part{F::Ramp,x,dir*6.*std::sin(incline),z+Rise*.5-6.*std::cos(incline),
            length,162.,12.,dir*90.,incline*Degrees});
  constexpr int count=24;
  for(int step=0;step<count;++step)
  {
   const double h=z+Rise*(step+1)/count;
   piece(F::Tread,x,dir*((step+.5)*1000./count-500.),h-21.,h,162.,1000./count+1.);
  }
  piece(F::Rail,547.5,0,z,z+Rise,9.,925.);
 }
 for(const Tier& hall:Halls)
 {
  const double z=First+Rise*hall.from,top=First+Rise*hall.to;
  if(!hall.from) floor(0,-hall.x,hall.x,hall.y);
  floor(hall.to,-hall.x,hall.x,hall.y);
  // The corner piers carry the gallery landings through the open halls.
  for(double x:{165.,917.}) for(double y:{-786.,786.})
   piece(F::Stone,x,y,z,top,64.,64.);
  for(int level=hall.from+1;level<hall.to;++level)
  {
   const double base=First+Rise*level;
   floor(level,143.,939.,810.);
   for(double side:{-1.,1.})
   {
    piece(F::Rail,side<0?153.:929.,0,base,base+108.,22.,1610.);
    piece(F::Rail,541.,side*800.,base,base+108.,775.,22.);
   }
  }
  // Real open lancets, a projecting belt course and a door to each
  // setback terrace. The bottom setback leads to both ward bridges.
  for(int face=0;face<4;++face)
  {
   const bool end=face<2;
   const double side=face%2?1.:-1.,span=end?hall.x:hall.y,edge=end?hall.y:hall.x;
   const auto wall=[&](F kind,double at,double width,double depth,double lo,double hi,double offset=0.)
   {
    const double out=side*(edge+offset);
    piece(kind,end?at:out,end?out:at,lo,hi,end?width:depth,end?depth:width);
   };
   const double opening=hall.to==3 && end ? (side<0?Links[0].b.x:Links[1].b.x)-RavenPlan::Castle.x : 0.;
   const bool gate=hall.to==3 && end;
   const auto parapet=[&](double a,double b)
   {
    wall(F::Rail,(a+b)*.5,b-a,58.,top,top+112.,-20.);
    const int teeth=int((b-a)/212.);
    for(int i=0;i<teeth;++i)
     wall(F::Trim,a+(i+.5)*(b-a)/teeth,99.,76.,top+112.,top+205.,-20.);
   };
   if(gate) {parapet(-span,opening-213.);parapet(opening+213.,span);}
   else parapet(-span,span);
   wall(F::Stone,0,2*span,80.,top-215.,top-36.,-30.);
   wall(F::Trim,0,2*span+80.,128.,top-105.,top-48.,-20.);
   wall(F::Gold,0,2*span+94.,140.,top-50.,top-36.,-20.);
   if(gate)
   {
    // Each bridge abuts a solid pier rather than an open window.
    wall(F::Stone,opening,452.,139.,z,top-42.,-30.);
    wall(F::Trim,opening,512.,181.,z+218.,z+305.,-12.);
   }
   if(!hall.from)
   {
    wall(F::Stone,0,2*span,80.,z,z+137.,-30.);
    // Three stepped courses transfer the outer walls to the island piers.
    for(int i=0;i<3;++i)
     wall(F::Trim,0,2*span-134.*i,277.+91.*i,z-115.-i*96.,z-15.-i*96.,-95.-i*167.);
   }
   else wall(F::Stone,0,418.,80.,z+332.,top-202.,-30.);
   for(double sign:{-1.,1.})
   {
    const double length=span-190.;
    if(hall.from) wall(F::Stone,sign*(span+190.)*.5,length,80.,z,z+137.,-30.);
    const int bays=hall.from==0?4:hall.from==3?3:2;
    const double pitch=length/bays;
    for(int i=0;i<=bays;++i)
    {
     const double at=sign*(190.+pitch*i);
     wall(F::Stone,at,168.,114.,z,top-190.,-34.);
     wall(F::Trim,at,218.,146.,top-354.,top-228.,-34.);
     if(i==bays) continue;
     const double centre=at+sign*pitch*.5;
     wall(F::Stone,centre,pitch,88.,z+136.,z+Rise*.98,-31.);
     wall(F::Stone,centre,pitch,88.,top-533.,top-214.,-31.);
     wall(F::Trim,centre,pitch,128.,z+Rise*.96,z+Rise*1.06,-31.);
    }
    // Silk standards on the gate piers.
    if(gate && std::abs(opening-sign*190.)<400.) continue;
    wall(F::Cloth,sign*190.,138.,14.,top-955.,top-248.,33.);
    wall(F::Gold,sign*190.,27.,13.,top-860.,top-350.,42.);
    wall(F::Gold,sign*190.,136.,13.,top-525.,top-496.,42.);
   }
  }
  // Staggered blue roofs step up to the paired western bell spires.
  for(double sx:{-1.,1.}) for(double sy:{-1.,1.})
  {
   const double r=hall.from==0?375.:hall.from==3?145.:hall.from==8?120.:183.;
   const double x=sx*(hall.x-r*.40),y=sy*(hall.y-r*.40);
   const double crown=top+(hall.to==16 && sx<0.?1110.:457.);
   const double peak=crown+r*(hall.to==16?4.25:2.85);
   piece(F::Drum,x,y,z-55.,crown,r*2.,r*2.);
   for(double h:{z+142.,top-186.,top+200.,crown-104.,crown-54.})
    piece(F::Ring,x,y,h,h+48.,2.16*r,2.16*r);
   piece(F::Slate,x,y,crown-10.,peak,2.48*r,2.48*r);
   piece(F::Ring,x,y,crown-36.,crown+10.,2.45*r,2.45*r);
   piece(F::Gold,x,y,peak-64.,peak+215.,20.,20.);
   piece(F::Cloth,x+113.,y,peak+73.,peak+201.,216.,15.);
   piece(F::Gold,x+95.,y,peak+116.,peak+138.,188.,19.);
  }
 }
}
}
