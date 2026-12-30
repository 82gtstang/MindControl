#pragma once
#include "RavenshollowPlan.h"
#include "RavenHighStairs.h"
#include <initializer_list>

// World positions for the ward circuit. Everything emitted by Build is local
// to the original keep in centimetres, including the landing at the old roof.
namespace RavenCitadel
{
using RavenPlan::Point;
enum class Finish { Stone, Paving, Drum, Rail, Oak, Ramp, Trim, Tread, Ring, Slate, Cloth, Gold, Leather, Linen, Timber, Count };
inline constexpr bool Solid(Finish kind) {return kind<=Finish::Ramp;}
struct Part
{
 Finish kind;
 double x,y,z,dx,dy,dz,yaw=0.,pitch=0.;
};

struct Link { Point a,b; };
struct Tier { int from,to;double x,y; };
inline constexpr double Degrees=57.29577951308232;
inline constexpr double Scale=7.,WingNear=17500.,WingFar=32300.;

// Central lift destinations use absolute world positions and floor heights.
// The side stairs and the lift share these landings.
struct Stop { double x,y,z; const char* name; };
inline constexpr Stop LiftStops[]={
 {-8500.,0.,-360.,"Prison cellar"},
 {-8500.,0.,0.,"West entrance"}, {-8500.,0.,1800.,"Lower keep"},
 {-8500.,0.,3120.,"Town battlements"}, {-8500.,0.,5320.,"Watch hall"},
 {-8500.,0.,7080.,"High gallery"}, {-8500.,0.,8840.,"Inner lookout"},
 {-8500.,0.,12600.,"Throne hall"}, {-8500.,0.,21840.,"Palace wings"},
 {-8500.,0.,37240.,"Royal arcade"}, {-8500.,0.,49560.,"Crown gallery"},
 {-8500.,0.,61880.,"Crown Hall"}};

// Keep the earlier fort inside the new one. Both use the same silhouette
// and joinery. The high stairs use a separate, unscaled run.
namespace Inner
{
inline constexpr Point Ward[]={
 RavenPlan::WestWall[7],RavenPlan::WestWall[8],RavenPlan::WestWall[9],
 RavenPlan::WestWall[10],RavenPlan::WestWall[11],RavenPlan::EastWall[11],
 RavenPlan::EastWall[10],RavenPlan::EastWall[9],RavenPlan::EastWall[8],RavenPlan::EastWall[7]};
inline constexpr Link Links[]={{Ward[2],{Ward[2].x,-2050.}},{Ward[6],{Ward[6].x,2050.}}};
inline constexpr double First=1800.,Rise=440.,Walk=First+3*Rise,Lookout=First+16*Rise;
inline constexpr Tier Halls[]={{0,3,2120.,2050.},{3,8,1540.,1450.},{8,12,1290.,1230.},{12,16,1050.,1010.}};

// Each floor above a stair has a level turning bay. All four tiers end
// at the near turn, adjacent to the main crossing aisle.
inline constexpr double Lane=216.,NearTurn=145.;
inline constexpr int TierIndex(int i){return i<3?0:i<8?1:i<12?2:3;}
inline constexpr double WallSign(int i){return TierIndex(i)%2?-1.:1.;}
inline constexpr double FarTurn(int i){return i<3?1245.:i<8?1035.:i<12?880.:665.;}
inline constexpr int FlightSign(int i){return (Halls[TierIndex(i)].to-i)%2?-1:1;}
inline constexpr double FlightX(int i)
{
 const auto& h=Halls[TierIndex(i)];
 const bool outer=(FlightSign(i)<0)==(h.from==0);
 return WallSign(i)*(h.x-(outer?285.:525.));
}

template<class Emit>
inline void Build(Emit emit,bool palace=false,unsigned galleryMask=0)
{
 using F=Finish;
 const double parapetHeight=palace?16.:110.;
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
   const double rise=bridge?1050.:1730.;
   const double underside=Walk-190.-rise*u*u;
   along(F::Trim,t*length,0,underside,Walk-112.,length/stones+1.,419.);
   if(palace)
   {
    // A raked stone soffit follows the curve below the ashlar courses.
    const double delta=-4.*rise*u/stones;
    const double tilt=std::atan2(delta,length/stones)*Degrees;
    piece(F::Trim,start.x-RavenPlan::Castle.x+tx*t*length,start.y+ty*t*length,
          underside-57.,underside+57.,std::hypot(delta,length/stones)+9.,444.,yaw,tilt);
   }
  }
  for(double side:{-1.,1.})
  {
   // In the outer palace, the central section lies inside the wing.
   const double beginRail=railEnd(first,tx,ty,side);
   const double endRail=palace && bridge?std::abs(start.y)-WingFar/Scale:length-railEnd(last,-tx,-ty,-side);
   along(F::Rail,(endRail+beginRail)*.5,side*204.,Walk-2.,Walk+parapetHeight,endRail-beginRail,44.);
   along(F::Trim,length*.5,side*216.,Walk-86.,Walk-45.,length,48.);
   const int teeth=int((endRail-beginRail)/265.);
   for(int i=0;i<teeth;++i)
    along(F::Trim,beginRail+(i+.5)*(endRail-beginRail)/teeth,side*204.,Walk+parapetHeight,Walk+186.,128.,58.);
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
   piece(F::Rail,x+dx*385.,y+dy*385.,Walk-1.,Walk+parapetHeight,49.,155.,yaw);
   if(sector%2==0) piece(F::Trim,x+dx*385.,y+dy*385.,Walk+parapetHeight,Walk+198.,60.,120.,yaw);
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
  // Recut just the inward ends of the two abbey-side palace ribs.
  // Their outer anchors stay put as the central passage opens up.
  const double shorten=palace && sy>0.?184.:0.;
  const double along=shorten*.5*std::cos(20./Degrees),drop=shorten*.5*std::sin(20./Degrees);
  piece(F::Trim,sx*(645.+along),sy*1215.,1300.-drop,1510.-drop,1530.-shorten,316.,0.,-sx*20.);
 }
 // A full floor for each hall, with smaller intermediate galleries
 // overlooking it. Every slab has a real opening for both stair lanes.
 const auto floor=[&](int level,double left,double right,double half)
 {
  const double z=First+Rise*level;
  if(palace)
  {
   piece(F::Paving,(right+left)*.5,0,z-36.,z,right-left,2.*half);
   return;
  }
  const double x=level?FlightX(level-1):460.,r=level?Lane*.5:95.;
  const double lo=level?NearTurn:-500.,hi=level?FarTurn(level-1):500.;
  const double end=level && FlightSign(level-1)<0?hi:lo;
  piece(F::Paving,(left+x-r)*.5,0.,z-36.,z,x-r-left,2.*half);
  piece(F::Paving,(right+x+r)*.5,0.,z-36.,z,right-x-r,2.*half);
  piece(F::Paving,x,(hi+half)*.5,z-36.,z,2.*r,half-hi);
  piece(F::Paving,x,(lo-half)*.5,z-36.,z,2.*r,half+lo);
  for(double side:{-1.,1.})
   piece(F::Rail,x+side*(level?r:r+8.),(lo+hi)*.5,z,z+107.,16.,hi-lo);
  piece(F::Rail,x,end,z,z+107.,2.*r,16.);
 };
 for(const Tier& hall:Halls)
 {
  const double z=First+Rise*hall.from,top=First+Rise*hall.to;
  if(!hall.from) floor(0,-hall.x,hall.x,hall.y);
  floor(hall.to,-hall.x,hall.x,hall.y);
  if(!palace)
  {
   // The flights hug alternate curtain walls. The spine and the arcade
   // carry the gallery along the entire wall, beyond the stair turn.
   const double side=WallSign(hall.from),outer=hall.x-285.,inner=outer-240.;
   const double aisle=inner-255.,far=FarTurn(hall.from),depth=far+195.;
   const double run=far-NearTurn,mid=(NearTurn+far)*.5;
   const double pitch=std::atan2(Rise,run);
   piece(F::Stone,side*(outer-120.),mid,z,top-36.,21.,run);
   for(double y:{-depth+40.,-276.,far-208.})
   {
    const double post=side*(aisle-15.);
    piece(F::Stone,post,y,z,top-36.,64.,64.);
    piece(F::Trim,post,y,top-180.,top-45.,104.,104.);
   }
   for(int level=hall.from;level<hall.to;++level)
   {
    const double x=FlightX(level),dir=FlightSign(level),base=First+Rise*level;
    if(level!=hall.from)
    {
     const double edge=side*(hall.x-80.),lip=side*aisle;
     floor(level,std::min(edge,lip),std::max(edge,lip),depth);
     piece(F::Rail,lip,0.,base,base+108.,20.,2.*depth);
     for(double sign:{-1.,1.})
      piece(F::Rail,(lip+edge)*.5,sign*depth,base,base+108.,std::abs(edge-lip),20.);
     piece(F::Rail,edge,0.,base,base+108.,18.,2.*depth);
    }
    // Use a shallow final tread on the short upper runs so the leading
    // edge of the capsule clears the seam at the next flat landing.
    const auto flight=[&](double start,double low,double distance,double climb,int count)
    {
     const double angle=std::atan2(climb,distance);
     emit(Part{F::Ramp,x,start+dir*(distance*.5+6.*std::sin(angle)),low+climb*.5-6.*std::cos(angle),
                std::hypot(climb,distance),Lane,12.,dir*90.,angle*Degrees});
     for(int step=0;step<count;++step)
     {
      const double h=low+climb*(step+.36)/count;
      piece(F::Tread,x,start+dir*(step+.5)*distance/count,h-21.,h,Lane,distance/count+1.);
     }
    };
    const double start=dir<0.?far:NearTurn;
    if(hall.from<8)flight(start,base,run,Rise,24);
    else
    {
     flight(start,base,run-60.,Rise-22.,hall.from==12?32:23);
     flight(start+dir*(run-60.),base+Rise-22.,60.,22.,2);
    }
    const double exposed=x+side*(std::abs(x)==outer?120.:-120.);
    piece(F::Rail,exposed,mid,base+Rise*.5-44.,base+Rise*.5+98.,
          run,17.,dir*90.,pitch*Degrees);
    piece(F::Gold,exposed,mid,base+Rise*.5+93.,base+Rise*.5+106.,run,20.,dir*90.,pitch*Degrees);
    // A blue lintel and gold ascending steps identify each new stair bay.
    if(level==hall.from)
    {
     piece(F::Cloth,x,start,base+275.,base+397.,248.,20.);
     for(int step=0;step<4;++step)
      piece(F::Gold,x+dir*(step-1.5)*34.,start-dir*12.,base+294.,base+315.+21.*step,34.,9.);
    }
    // On the quiet end, each floor has a small room and an open loggia.
    const double room=side*(inner+120.),back=-depth+98.;
    for(double jamb:{-1.,1.})
     piece(F::Stone,room+jamb*211.,-300.,base,base+405.,174.,39.);
    piece(F::Stone,room,-300.,base+262.,base+405.,270.,39.);
    piece(F::Stone,room,back,base,base+405.,590.,34.);
    piece(F::Cloth,room,back+21.,base+48.,base+333.,181.,9.);
    piece(F::Gold,room,back+28.,base+82.,base+269.,26.,7.);
    piece(F::Trim,room,-300.,base+247.,base+272.,321.,59.);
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
    wall(F::Rail,(a+b)*.5,b-a,58.,top,top+parapetHeight+2.,-20.);
    const int teeth=int((b-a)/212.);
    for(int i=0;i<teeth;++i)
     wall(F::Trim,a+(i+.5)*(b-a)/teeth,99.,76.,top+parapetHeight+2.,top+205.,-20.);
   };
   if(gate && palace)
   {
    const double second=opening+(side<0.?550.:-550.);
    const double a=side<0.?opening:second,b=side<0.?second:opening;
    const double wa=side<0.?213.:100.,wb=side<0.?100.:213.;
    parapet(-span,a-wa);parapet(a+wa,b-wb);parapet(b+wb,span);
   }
   else if(gate) {parapet(-span,opening-213.);parapet(opening+213.,span);}
   else if(!palace && hall.to==16 && end && side>0.)
   {
    parapet(-span,-HighStairs::Half);
    parapet(HighStairs::Half,span);
   }
   else if(!palace && !end && (galleryMask & (1u<<(TierIndex(hall.from)+1))))
   {
    // Doors through the outer edge of the original setback. Both sides
    // beyond the gate are on the new stepped-on slab at the same height.
    parapet(-span,-180.);parapet(180.,span);
   }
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
   const double sill=palace?16.:137.;
   if(!hall.from)
   {
    if(!palace && (galleryMask&1u) && end)
     for(double sign:{-1.,1.}) wall(F::Stone,sign*(span+180.)*.5,span-180.,80.,z,z+sill,-30.);
    else wall(F::Stone,0,2*span,80.,z,z+sill,-30.);
    // Three stepped courses transfer the outer walls to the island piers.
    for(int i=0;i<3;++i)
     wall(F::Trim,0,2*span-134.*i,277.+91.*i,z-115.-i*96.,z-15.-i*96.,-95.-i*167.);
   }
   else wall(F::Stone,0,418.,80.,z+332.,top-202.,-30.);
   for(double sign:{-1.,1.})
   {
    const double length=span-190.;
    if(hall.from) wall(F::Stone,sign*(span+190.)*.5,length,80.,z,z+sill,-30.);
    const int bays=hall.from==0?4:hall.from==3?3:2;
    const double pitch=length/bays;
    for(int i=0;i<=bays;++i)
    {
     const double at=sign*(190.+pitch*i);
     wall(F::Stone,at,168.,114.,z,top-190.,-34.);
     wall(F::Trim,at,218.,146.,top-354.,top-228.,-34.);
     if(i==bays) continue;
     const double centre=at+sign*pitch*.5;
     if(!palace) wall(F::Stone,centre,pitch,88.,z+136.,z+Rise*.98,-31.);
     wall(F::Stone,centre,pitch,88.,top-533.,top-214.,-31.);
     if(!palace) wall(F::Trim,centre,pitch,128.,z+Rise*.96,z+Rise*1.06,-31.);
     else
     {
      // Twin courses of angled voussoirs frame each broad outer window.
      for(double lean:{-1.,1.})
      {
       const double tangent=centre+lean*pitch*.21,away=side*(edge-28.);
       piece(F::Trim,end?tangent:away,end?away:tangent,top-643.,top-540.,pitch*.63,124.,end?0.:90.,-lean*32.);
      }
     }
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
 // Blue runners and gold chevrons mark each change of direction from the lift,
 // through the open side gates and out onto the two offset bridges.
 if(!palace)
 {
  const auto mark=[&](double cx,double cy,double heading,double height=Walk)
  {
   for(double lean:{-1.,1.})
   {
    const double yaw=heading+lean*38.;
    piece(F::Gold,cx-47.*std::cos(yaw/Degrees),cy-47.*std::sin(yaw/Degrees),
          height+1.8,height+3.,114.,18.,yaw);
   }
  };
  // The runner begins directly ahead of the lower stair, in the player's
  // initial view, and turns around the outside of the first flight.
  const double turn=FarTurn(0)+99.,x0=FlightX(0);
  piece(F::Cloth,460.,(turn+510.)*.5,First+.3,First+1.,158.,turn-510.);
  piece(F::Cloth,(460.+x0)*.5,turn,First+.4,First+1.1,x0-460.+158.,158.);
  mark(460.,810.,90.,First);
  mark(460.,1135.,90.,First);
  for(double x:{805.,1270.,1630.})mark(x,turn,0.,First);
  mark(x0,turn-51.,-90.,First);
  for(const auto& link:Links)
  {
   const double x=link.b.x-RavenPlan::Castle.x,side=link.b.y>0.?1.:-1.;
   piece(F::Cloth,0.,side*970.,Walk+.3,Walk+1.,175.,1500.);
   piece(F::Cloth,x*.5,side*1730.,Walk+.3,Walk+1.,std::abs(x),175.);
   piece(F::Cloth,x,side*1890.,Walk+.3,Walk+1.,175.,320.);
   for(double along:{456.,985.,1410.})mark(0.,side*along,side*90.);
   mark(x*.65,side*1730.,x>0.?0.:180.);
   mark(x,side*1980.,side*90.);
  }
 }
}
}

inline constexpr double First=Inner::First*Scale,Walk=Inner::Walk*Scale,Lookout=Inner::Lookout*Scale;
inline constexpr Point expanded(Point p)
{
 return {RavenPlan::Castle.x+(p.x-RavenPlan::Castle.x)*Scale,p.y*Scale};
}
inline constexpr Point Ward[]={
 expanded(Inner::Ward[0]),expanded(Inner::Ward[1]),expanded(Inner::Ward[2]),expanded(Inner::Ward[3]),
 expanded(Inner::Ward[4]),expanded(Inner::Ward[5]),expanded(Inner::Ward[6]),expanded(Inner::Ward[7]),
 expanded(Inner::Ward[8]),expanded(Inner::Ward[9])};
inline constexpr Tier enlarged(Tier h) {return {h.from,h.to,h.x*Scale,h.y*Scale};}
inline constexpr Tier Halls[]={enlarged(Inner::Halls[0]),enlarged(Inner::Halls[1]),
                               enlarged(Inner::Halls[2]),enlarged(Inner::Halls[3])};
struct PalaceWing { double x,y,hx,hy; };
inline constexpr PalaceWing Wing[]={
 {Ward[2].x,-(WingFar+WingNear)*.5,6000.,(WingFar-WingNear)*.5},
 {Ward[6].x, (WingFar+WingNear)*.5,6000.,(WingFar-WingNear)*.5}};
inline constexpr Link Links[]={
 {Ward[2],expanded(Inner::Links[0].b)}, {Ward[6],expanded(Inner::Links[1].b)},
 {{Wing[0].x+3850.,-WingNear},{Wing[0].x+3850.,-14350.}},
 {{Wing[1].x-3850., WingNear},{Wing[1].x-3850., 14350.}}};

// Bed depths sampled against the slope under each tower, in world cm.
// Keep solid masonry above the buried chambers. The narrowest footing
// is beside the ridge trail beyond the eastern gate.
struct Footing {Point site;double radius,bed;};
inline constexpr Footing Foundations[]={
 {Ward[0],1250.,0.},{Ward[1],1250.,330.},{Ward[2],1250.,820.},{Ward[3],1250.,-50.},
 {Ward[4],1250.,220.},{Ward[5],940.,-510.},{Ward[6],1250.,470.},{Ward[7],1250.,-80.},
 {Ward[8],1250.,160.},{Ward[9],1250.,0.},
 {{-19400.,-14250.},1150.,-35.},{{-19400.,14250.},1150.,-180.},
 {{6400.,-14250.},1150.,270.},{{6400.,14250.},1150.,480.},
 {{Wing[0].x,Wing[0].y},1250.,250.},{{Wing[1].x,Wing[1].y},1250.,1310.}};
inline constexpr double WingGallery=Walk+2420.;

template<class Emit>
inline void Build(Emit emit,unsigned ascentMask=0,bool furnishedCourt=false,unsigned galleryMask=0)
{
 using F=Finish;
 Inner::Build(emit,false,galleryMask);
 Inner::Build([&](Part p)
 {
  p.x*=Scale;p.y*=Scale;p.z*=Scale;
  p.dx*=Scale;p.dy*=Scale;p.dz*=Scale;
  HighStairs::Slab(p,emit,ascentMask);
 },true);
 static_assert(Inner::Lookout==HighStairs::Roof && First==HighStairs::Court && Walk==HighStairs::Bridges);
 HighStairs::Build<Part>(emit);
 const auto block=[&](F kind,double x,double y,double bottom,double top,double dx,double dy,double yaw=0.,double pitch=0.)
 {
  emit(Part{kind,x,y,(bottom+top)*.5,dx,dy,top-bottom,yaw,pitch});
 };
 const auto rib=[&](F kind,Point a,double low,Point b,double high,double width,double depth)
 {
  const double length=std::sqrt(RavenPlan::Dist2(a,b));
  const double yaw=std::atan2(b.y-a.y,b.x-a.x)*Degrees;
  const double tilt=std::atan2(high-low,length)*Degrees;
  emit(Part{kind,(a.x+b.x)*.5,(a.y+b.y)*.5,(low+high)*.5,
            std::hypot(length,high-low),width,depth,yaw,tilt});
 };
 // Buttresses transfer the upper palace to four hillside piers well
 // outside the old houses and the drawbridge. The old town remains open.
 for(int i=0;i<16;++i)
 {
  const auto& foot=Foundations[i];
  const double x=foot.site.x-RavenPlan::Castle.x,y=foot.site.y,d=2.*foot.radius;
  const double top=i<10?6500.:i<14?5320.:Walk-865.;
  block(F::Drum,x,y,foot.bed,top,d,d);
  for(double fraction:{.31,.67,.92})
  {
   const double z=foot.bed+(top-foot.bed)*fraction;
   block(F::Ring,x,y,z,z+134.,d+210.,d+210.);
  }
  if(i<10)
  {
   for(int tier=0;tier<4;++tier)
    block(F::Ring,x,y,5000.+tier*349.,5370.+tier*349.,d+325.*tier,d+325.*tier);
  }
  else if(i<14)
  {
   const double sx=x<0.?-1.:1.,sy=y<0.?-1.:1.;
   rib(F::Stone,{x,y},4240.,{sx*8450.,sy*8450.},7390.,2460.,1960.);
   rib(F::Trim,{x,y},4910.,{sx*9850.,sy*9960.},10310.,2050.,1540.);
  }
  else for(double side:{-1.,1.})
  {
   rib(F::Stone,{x,y},13200.,{x+side*5110.,y},Walk-775.,1560.,1330.);
   rib(F::Trim,{x,y},13200.,{x,y+side*6180.},Walk-775.,1590.,1290.);
  }
 }
 // A low, non-blocking inlay at each stop. All arrivals stand directly
 // on the original floor, even at the western entrance and in the cellar.
 for(const auto& stop:LiftStops)
 {
  const double x=stop.x-RavenPlan::Castle.x,y=stop.y,z=stop.z;
  for(double turn:{0.,45.})
  {
   block(F::Gold,x,y,z+.2,z+1.+turn*.005,259.,259.,turn);
   block(F::Cloth,x,y,z+1.,z+1.5+turn*.005,225.,225.,turn);
   block(F::Gold,x,y,z+1.55,z+2.+turn*.005,23.,198.,turn);
   block(F::Gold,x,y,z+1.55,z+2.3+turn*.005,198.,23.,turn);
  }
 }

 // At palace scale the terrace is too long to see the whole turn from
 // the lift. Place repeated waymarks at player scale on the actual route.
 for(double side:{-1.,1.})
 {
  constexpr double terrace=11900.;
  const auto mark=[&](double x,double y,double heading)
  {
   block(F::Cloth,x,y,Walk+.3,Walk+1.3,216.,216.);
   for(double sign:{-1.,1.})
   {
    const double yaw=heading+sign*40.;
    block(F::Gold,x-52.*std::cos(yaw/Degrees),y-52.*std::sin(yaw/Degrees),
          Walk+1.4,Walk+3.8,137.,22.,yaw);
   }
  };
  for(double y=550.;y<terrace;y+=960.)mark(0.,side*y,side*90.);
  const double mainX=Links[side<0.?0:1].b.x-RavenPlan::Castle.x;
  for(double x=side<0.?545.:1480.;x<std::abs(mainX)-180.;x+=894.)mark(side*x,side*terrace,side<0.?180.:0.);
  if(side<0.)mark(840.,-terrace,0.);
  for(const auto& link:Links)
  {
   if(side*link.b.y<0.)continue;
   const double x=link.b.x-RavenPlan::Castle.x;
   for(double y:{terrace+342.,terrace+1330.,terrace+2290.})mark(x,side*y,side*90.);
  }
 }
 // A four-bay nave inside each tier. The piers carry diagonal ribs and
 // suspended bronze chandeliers, leaving both crossing aisles clear.
 for(const auto& hall:Halls)
 {
  const double z=First+Scale*Inner::Rise*hall.from,ceiling=First+Scale*Inner::Rise*hall.to-252.;
  const double h=ceiling-z;
  for(double sx:{-1.,1.}) for(double sy:{-1.,1.})
  {
   const double x=sx*hall.x*.54,y=sy*hall.y*.44;
   block(F::Drum,x,y,z,ceiling,695.,695.);
   block(F::Drum,x,y,z,z+370.,1020.,1020.);
   for(double u:{.056,.54,.59,.67})
    block(F::Ring,x,y,z+u*h,z+u*h+153.,924.,924.);
   rib(F::Trim,{x,y},z+.68*h,{0.,0.},ceiling-270.,402.,474.);
   rib(F::Trim,{x,y},z+.62*h,{x,0.},ceiling-280.,360.,408.);
   rib(F::Trim,{x,y},z+.62*h,{0.,y},ceiling-280.,360.,408.);
   block(F::Cloth,x-sx*361.,y,z+.16*h,z+.53*h,42.,568.);
   block(F::Gold,x-sx*393.,y,z+.22*h,z+.49*h,29.,66.);
   block(F::Gold,x-sx*393.,y,z+.39*h,z+.40*h,29.,512.);
   const double lampX=x*.52,lampY=y*.52,drop=z+.45*h;
   block(F::Gold,lampX,lampY,drop,ceiling,36.,36.);
   for(int spoke=0;spoke<6;++spoke)
   {
    const double yaw=spoke*60.,c=std::cos(yaw/Degrees),t=std::sin(yaw/Degrees);
    block(F::Gold,lampX+c*206.,lampY+t*206.,drop-31.,drop+31.,437.,52.,yaw);
    block(F::Trim,lampX+c*398.,lampY+t*398.,drop,drop+173.,68.,68.);
   }
  }
 }
 // Keep the original throne as a fallback for a missing court export.
 if(!furnishedCourt)
 {
 // Short broad risers keep the royal dais accessible on foot.
 block(F::Cloth,-3100.,0,First+.25,First+1.5,5630.,868.);
 for(int step=0;step<8;++step)
  block(F::Stone,-5960.-step*100.,0,First,First+18.*(step+1),100.,2520.-step*43.);
 constexpr double dais=First+144.;
 block(F::Stone,-7730.,0,First,dais,2040.,2220.);
 block(F::Stone,-7720.,0,dais,dais+108.,478.,443.);
 block(F::Stone,-7920.,0,dais,dais+968.,122.,475.);
 block(F::Gold,-7850.,0,dais+100.,dais+992.,26.,498.);
 block(F::Cloth,-7828.,0,dais+118.,dais+910.,23.,393.);
 block(F::Cloth,-7640.,0,dais+108.,dais+126.,340.,388.);
 block(F::Slate,-7730.,0,dais+2220.,dais+3970.,3460.,3460.);
 block(F::Ring,-7730.,0,dais+2100.,dais+2260.,3220.,3220.);
 block(F::Gold,-7730.,0,dais+3890.,dais+4280.,84.,84.);
 for(double side:{-1.,1.})
 {
  block(F::Stone,-7690.,side*239.,dais,dais+217.,461.,58.);
  block(F::Gold,-7690.,side*239.,dais+217.,dais+254.,490.,81.);
  block(F::Gold,-7890.,side*250.,dais+190.,dais+1130.,108.,81.);
  block(F::Gold,-3100.,side*440.,First+.7,First+2.,5620.,35.);
  for(double x:{-8550.,-6910.})
  {
   block(F::Drum,x,side*987.,dais,dais+2130.,209.,209.);
   for(double z:{dais+164.,dais+1900.}) block(F::Ring,x,side*987.,z,z+104.,340.,340.);
  }
 }
 }
 // Leave a walking loop outside the east and west gallery return stairs.
 // The pierced crown still frames the open rooftop hall.
 for(int i=0;i<12;++i)
 {
  const double yaw=i*30.+15.,x=3100.*std::cos(yaw/Degrees),y=3100.*std::sin(yaw/Degrees);
  const double tip=Lookout+(i%2?2110.:2600.);
  block(F::Drum,x,y,Lookout,Lookout+1470.,311.,311.);
  block(F::Gold,x,y,Lookout+1340.,Lookout+1550.,380.,380.,yaw);
  block(F::Slate,x,y,Lookout+1510.,tip,528.,528.);
  block(F::Gold,x,y,tip-55.,tip+230.,63.,63.);
  const double axis=(yaw+15.)/Degrees;
  block(F::Gold,2994.37*std::cos(axis),2994.37*std::sin(axis),Lookout+1370.,Lookout+1490.,1670.,100.,yaw+105.);
 }
 // Flanking palaces enclose the middle of each great bridge. A second
 // approach reaches the side aisle, bypassing the open ward crossing.
 for(int i=0;i<2;++i)
 {
  const double side=i==0?-1.:1.;
  const auto& wing=Wing[i];
  const double x=wing.x-RavenPlan::Castle.x,y=wing.y;
  const auto wingPart=[&](F kind,double u,double v,double bottom,double top,double dx,double dy,double yaw=0.,double pitch=0.)
  {
   block(kind,x+side*u,y+side*v,Walk+bottom,Walk+top,dx,dy,yaw,pitch);
  };
  const double start=std::abs(Links[i].b.y)-std::abs(y);
  for(double dir:{-1.,1.})
  {
   {
    const Point run{start,-wing.hy};
    const double mid=(run.x+run.y)*.5,len=run.y-run.x;
    wingPart(F::Rail,dir*1470.,mid,0.,114.,212.,len);
    for(int n=0;n<int(len/1380.);++n)
     wingPart(F::Trim,dir*1470.,run.x+(n+.5)*1380.,114.,582.,220.,665.);
   }
   // The raised central road is already part of the bridge floor.
   wingPart(F::Paving,dir*(wing.hx+1582.)*.5,0,-540.,0.,wing.hx-1582.,2.*wing.hy);
   wingPart(F::Rail,dir*5880.,0,0.,112.,222.,2.*wing.hy);
   // Straight, human-height safety parapet and alternating merlons.
   wingPart(F::Rail,-3850.+dir*590.,(start-wing.hy)*.5,0.,115.,88.,-wing.hy-start);
   for(int n=0;n<4;++n)
    wingPart(F::Trim,-3850.+dir*590.,start+(n+.5)*787.5,115.,348.,118.,390.);
  }
  wingPart(F::Paving,-3850.,(start-wing.hy)*.5,-245.,0.,1280.,-wing.hy-start);
  for(int voussoir=0;voussoir<12;++voussoir)
  {
   const double t=(voussoir+.5)/12.;
   wingPart(F::Trim,-3850.,start+t*(-wing.hy-start),-330.-1220.*(2.*t-1.)*(2.*t-1.),
            -243.,1220.,(-wing.hy-start)/12.+1.);
  }
  // End walls leave the through route and side bridge completely open.
  for(double sign:{-1.,1.})
  {
   wingPart(F::Stone,0,sign*7160.,4840.,5860.,12000.,443.);
   wingPart(F::Rail,3650.,sign*7330.,0.,115.,4690.,140.);
   if(sign>0.) wingPart(F::Rail,-3650.,7330.,0.,115.,4690.,140.);
   else
   {
    wingPart(F::Rail,-2240.,-7330.,0.,115.,1910.,140.);
    wingPart(F::Rail,-5250.,-7330.,0.,115.,1440.,140.);
   }
   for(double u:{-4830.,-2740.,1900.,4760.})
    wingPart(F::Stone,u,sign*7160.,0.,5100.,570.,482.);
   // Paired apses, stone courses, large arrow windows and a pitched nave.
   for(int bay=0;bay<=6;++bay)
   {
    const double v=-7080.+bay*2360.;
    wingPart(F::Stone,sign*5730.,v,0.,4910.,590.,500.);
    wingPart(F::Trim,sign*5730.,v,3780.,4220.,724.,752.);
    if(bay==6) continue;
    for(double slope:{-1.,1.})
     wingPart(F::Trim,sign*5730.,v+1180.+slope*550.,4320.,4680.,1550.,549.,90.,-slope*side*36.);
   }
   wingPart(F::Stone,sign*5780.,0,4840.,5880.,663.,14980.);
   wingPart(F::Gold,sign*5780.,0,5390.,5480.,780.,15090.);
   wingPart(F::Cloth,sign*3020.,0,7450.,7730.,7190.,15240.,0.,-sign*side*31.);
   for(double end:{-1.,1.})
   {
    const double u=sign*5630.,v=end*6990.;
    const double tower=5900.+(end>0.?680.:0.);
    wingPart(F::Drum,u,v,-890.,tower,1760.,1760.);
    for(double h:{-550.,3280.,tower-351.,tower-120.}) wingPart(F::Ring,u,v,h,h+128.,1930.,1930.);
    wingPart(F::Slate,u,v,tower-35.,tower+2570.,2150.,2150.);
    wingPart(F::Gold,u,v,tower+2440.,tower+2960.,72.,72.);
    wingPart(F::Cloth,u+side*334.,v,tower+2660.,tower+2910.,652.,48.);
   }
  }
  wingPart(F::Gold,0,0,9430.,9530.,160.,15260.);
  // One broad staircase per wing climbs to a transverse minstrel gallery.
  // The aisle on the opposite side remains open to the extra bridge.
  constexpr double run=5800.,rise=WingGallery-Walk,lane=3400.;
  const double tilt=std::atan2(rise,run);
  const double angle=side*90.;
  emit(Part{F::Ramp,x+side*lane,y+side*(-1000.+6.*std::sin(tilt)),
            Walk+rise*.5-6.*std::cos(tilt),std::hypot(run,rise),944.,12.,angle,tilt*Degrees});
  for(int n=0;n<121;++n)
  {
   const double h=rise*(n+1)/121.;
   wingPart(F::Tread,lane,-3900.+run*(n+.5)/121.,h-23.,h,950.,run/121.+1.);
  }
  for(double sign:{-1.,1.})
  {
   wingPart(F::Rail,lane+sign*492.,-1000.,rise*.5-88.,rise*.5+117.,std::hypot(run,rise),47.,angle,tilt*Degrees);
   wingPart(F::Rail,lane+sign*492.,2860.,rise,rise+126.,49.,1920.);
   wingPart(F::Rail,sign*4630.,4780.,rise,rise+129.,54.,2020.);
   wingPart(F::Drum,sign*3950.,5270.,0.,rise-112.,340.,340.);
   wingPart(F::Drum,sign*1940.,4120.,0.,rise-112.,340.,340.);
  }
  wingPart(F::Paving,lane,2850.,rise-128.,rise,1050.,1900.);
  wingPart(F::Paving,0,4800.,rise-128.,rise,9310.,2000.);
  wingPart(F::Rail,0,5770.,rise,rise+128.,9260.,60.);
  wingPart(F::Rail,-880.,3820.,rise,rise+128.,7500.,60.);
  wingPart(F::Rail,4270.,3820.,rise,rise+128.,729.,60.);
 }
}
}
