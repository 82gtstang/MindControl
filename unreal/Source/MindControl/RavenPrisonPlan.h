#pragma once
#include "RavenUnder.h"
#include <cmath>
#include <initializer_list>

// The keep's cellar, gaol and sea cave share the same local coordinates.
// Locations passed to the predicates use the soles of the character's feet.
namespace RavenPrison
{
using namespace RavenUnder;
inline constexpr double StairX=370., StairWidth=300., StairStart=470., StairEnd=-1080.;
inline constexpr double Floor=-1030., GateY=-1910., SealY=-2600., Ceiling=-600.;
inline constexpr double EscapeStart=-2720., EscapeEnd=-4440., CaveY=-4600., CaveFloor=-2000.;

inline bool InCell(double x,double y,double feet)
{
 return std::abs(x)<=360. && y<=GateY+20. && y>=SealY-30. && feet>=Floor-60. && feet<=Floor+290.;
}

// Only drop the portcullis when the entire capsule is through it. The
// trigger extends to the far wall so sprinting doesn't skip a narrow pad.
inline bool Trigger(double x,double y,double feet)
{
 return InCell(x,y,feet) && y<=GateY-145.;
}

inline bool NearStone(double x,double y,double feet)
{
 // Also permit use on the cave side if a returning traveller finds it shut.
 return std::abs(x)<=194. && std::abs(y-SealY)<=226. && feet>=Floor-115. && feet<=Floor+150.;
}

inline bool InPrison(double x,double y,double feet)
{
 if(y>StairEnd)
 {
  if(y>StairStart || std::abs(x-StairX)>StairWidth*.5) return false;
  const double tread=Floor+(-360.-Floor)*(y-StairEnd)/(StairStart-StairEnd);
  return feet>=tread-60. && feet<=tread+280.;
 }
 if(y>=SealY-30.) return std::abs(x)<=1560. && feet>=Floor-60. && feet<=Floor+290.;
 if(y<CaveY || std::abs(x)>210.) return false;
 const double tread=y>EscapeStart?Floor:y<EscapeEnd?CaveFloor:
                    CaveFloor+(Floor-CaveFloor)*(y-EscapeEnd)/(EscapeStart-EscapeEnd);
 return feet>=tread-60. && feet<=tread+240.;
}

template<class Emit> inline void Build(Emit emit)
{
 using F=Finish;
 const auto box=[&](F kind,double x,double y,double base,double top,double dx,double dy,double yaw=0.)
 {
  emit(Part{kind,x,y,(base+top)*.5,dx,dy,top-base,yaw});
 };
 // Each stair has cut treads over a thin, flush walkable surface. Local
 // forward is +Y. Offset the slabs along their normal to meet both landings.
 const auto stairs=[&](double x,double width,double from,double to,double high,double low,int steps,bool covered)
 {
  const double run=from-to,drop=high-low,angle=std::atan2(drop,run);
  const double pitch=angle*57.29577951308232,c=std::cos(angle),s=std::sin(angle);
  const double length=std::hypot(run,drop),y=(from+to)*.5,z=(high+low)*.5;
  emit(Part{F::Ramp,x,y+6.*s,z-6.*c,length,width,12.,90.,pitch});
  if(covered) emit(Part{F::Stone,x,y-22.*s,z+350.+22.*c,length,width,44.,90.,pitch});
  for(int step=0;step<steps;++step)
  {
   const double h=high-drop*step/steps;
   box(F::Tread,x,from-run*(step+.5)/steps,h-32.,h,width,run/steps+.5);
  }
 };
 const auto torch=[&](double x,double y,double z,double bracketX,double bracketY)
 {
  box(F::Bars,x+bracketX*.5,y+bracketY*.5,z-55.,z-46.,std::abs(bracketX)+8.,std::abs(bracketY)+8.);
  box(F::Bars,x,y,z-67.,z-6.,9.,9.);
  box(F::Bars,x,y,z-24.,z-12.,25.,25.,45.);
  box(F::Flame,x,y,z-12.,z+19.,15.,15.,45.);
  box(F::Flame,x+3.,y,z+14.,z+31.,7.,8.);
  box(F::Basket,x,y,z-44.,z+19.,56.,56.);
 };

 stairs(StairX,StairWidth,StairStart,StairEnd,-360.,Floor,38,false);
 box(F::Stone,StairX,StairStart+20.,Floor-48.,-400.,StairWidth,40.);
 for(double side:{-1.,1.})
 {
  const double x=StairX+side*(StairWidth*.5+24.);
  // These parapets rise above the cellar floor on both long edges of the cut.
  box(F::Stone,x,-115.,Floor-48.,-124.,48.,1170.);
  box(F::Trim,x,-115.,-132.,-110.,55.,1170.);
  box(F::Stone,x,-890.,Floor-48.,-550.,48.,380.);
  for(double y:{420.,-120.,-625.}) box(F::Trim,x,y,-375.,-86.,64.,58.);
 }
 box(F::Stone,StairX,-700.,Ceiling,-380.,StairWidth,44.);
 box(F::Stone,StairX,-890.,Ceiling,-550.,StairWidth,380.);
 torch(497.,-380.,-490.,23.,0.);

 // Receiving hall, with a high groined ceiling, five lock-ups and an
 // unobstructed turn from the east stair to the middle door.
 box(F::Paving,0.,(StairEnd+EscapeStart)*.5,Floor-48.,Floor,3120.,StairEnd-EscapeStart);
 box(F::Stone,0.,-1855.,Ceiling,-550.,3120.,1550.);
 box(F::Stone,-670.,-1056.,Floor,Ceiling,1780.,48.);
 box(F::Stone,1040.,-1056.,Floor,Ceiling,1040.,48.);
 for(double side:{-1.,1.})
 {
  box(F::Stone,side*1584.,-1855.,Floor,Ceiling,48.,1550.);
  box(F::Stone,side*845.,SealY,Floor,Ceiling,1430.,60.);
  for(double x:{380.,970.})
  {
   box(F::Stone,side*x,-2240.,Floor,Ceiling,40.,720.);
   box(F::Trim,side*x,-1880.,Floor,Ceiling,62.,38.);
   box(F::Trim,side*x,-1859.,Ceiling-132.,Ceiling-105.,90.,50.);
  }
  // A high beam over each bay, carried by stepped stone corbels.
  for(double x:{380.,970.,1530.})
  {
   box(F::Trim,side*x,-1480.,Ceiling-37.,Ceiling,42.,800.);
   for(double dir:{-1.,1.}) for(int i=0;i<3;++i)
    box(F::Trim,side*x,-1480.+dir*(362.-32.*i),Ceiling-110.+31.*i,Ceiling-59.+31.*i,54.,76.);
  }
  torch(side*380.,-1837.,Floor+221.,0.,-36.);
  torch(side*335.,-2495.,Floor+190.,25.*side,0.);
 }
 box(F::Stone,0.,GateY,Floor+300.,Ceiling,3120.,48.);
 box(F::Stone,0.,SealY,Floor+300.,Ceiling,260.,60.);
 // The gate pieces all belong to one switchable group. Adjacent bars and
 // jambs remain solid even when the portcullis is raised.
 const auto grille=[&](F kind,double centre,double span)
 {
  const int count=int(span/24.+.5);
  for(int i=0;i<count;++i)
   box(kind,centre+span*((i+.5)/count-.5),GateY,Floor,Floor+300.,8.,13.);
  for(double h:{18.,100.,270.}) box(kind,centre,GateY,Floor+h,Floor+h+14.,span,17.);
  for(double side:{-1.,1.}) box(kind,centre+side*(span*.5-6.),GateY,Floor,Floor+300.,12.,20.);
 };
 grille(F::Gate,0.,240.);
 box(F::Vault,0.,GateY+48.,Floor+266.,Floor+375.,414.,62.);
 box(F::Gate,84.,GateY-12.,Floor+86.,Floor+127.,42.,17.);
 for(double side:{-1.,1.})
 {
  grille(F::Iron,side*240.,240.);
  grille(F::Iron,side*675.,550.);
  grille(F::Iron,side*1285.,590.);
  for(double x:{675.,1285.})
  {
   box(F::Pennon,side*(x-96.),GateY+36.,Floor+143.,Floor+371.,117.,32.);
   box(F::Bars,side*(x+69.),GateY+14.,Floor+78.,Floor+136.,42.,18.);
   for(double dx:{-99.,99.}) box(F::Bars,side*x+dx,GateY+10.,Floor,Floor+299.,14.,14.);
  }
  for(double x:{238.,675.,1285.})
   box(F::Strap,side*x,GateY+10.,Floor+71.,Floor+288.,112.,35.);
 }
 // Uneven courses and a lozenge carved into the push stone. Every raised
 // detail withdraws with it, leaving only the crystal jambs on the wall.
 box(F::Seal,0.,SealY,Floor,Floor+300.,260.,49.);
 for(int row=0;row<5;++row)
 {
  const bool end=row==0 || row==4;
  const double base=Floor+row*60.+2.;
  const double seam=row==0?-24.:31.;
  for(double side:{-1.,1.})
  {
   const double inner=end?seam:side*(row==2?64.:69.);
   const double outer=side*130.;
   box(F::Seal,(outer+inner)*.5,SealY+27.,base,base+56.,std::abs(outer-inner)-3.,14.+side*(row%3-1)*5.);
  }
 }
 box(F::Seal,0.,SealY+29.,Floor+64.,Floor+236.,122.,22.);
 emit(Part{F::Seal,0.,SealY+42.,Floor+150.,78.,9.,78.,0.,45.});
 emit(Part{F::Seal,0.,SealY+48.,Floor+150.,49.,6.,49.,0.,45.});
 for(double side:{-1.,1.})
 {
  const double x=side*156.;
  box(F::Trim,x,SealY+30.,Floor,Floor+300.,40.,12.);
  for(double h:{78.,150.,222.}) emit(Part{F::Crystal,x,SealY+39.,Floor+h,15.,8.,15.,0.,45.});
  box(F::Trim,x,SealY+33.,Floor+288.,Floor+315.,57.,27.);
 }
 box(F::Trim,0.,SealY+33.,Floor+315.,Floor+335.,370.,31.);
 // Groups of five tally marks beside the prisoner's bunk.
 for(int group=0;group<3;++group)
 {
  const double y=-2180.+group*57.;
  for(int i=0;i<4;++i) box(F::Trim,-359.,y+i*9.,Floor+126.,Floor+159.,3.,3.);
  emit(Part{F::Trim,-359.,y+13.,Floor+142.,47.,3.,3.,90.,27.});
 }

 // Timber bunks with straw bolsters and the chains beside them.
 const auto bunk=[&](double x,double y,double side)
 {
  for(double end:{-1.,1.}) for(double edge:{-1.,1.})
   box(F::Wood,x+edge*41.,y+end*91.,Floor,Floor+59.,12.,12.);
  box(F::Wood,x,y,Floor+38.,Floor+56.,100.,206.);
  box(F::Plank,x,y,Floor+56.,Floor+70.,91.,199.);
  box(F::Trim,x,y-66.,Floor+68.,Floor+92.,73.,47.);
  const double hook=x+side*73.;
  box(F::Bars,hook,y,Floor+202.,Floor+228.,13.,25.);
  for(int i=0;i<8;++i) box(F::Bars,hook,y,Floor+202.-13.*i,Floor+218.-13.*i,i%2?9.:5.,i%2?5.:9.);
  box(F::Bars,hook,y,Floor+89.,Floor+111.,19.,19.,45.);
 };
 bunk(-280.,-2295.,-1.);
 for(double side:{-1.,1.})
 {
  bunk(side*870.,-2370.,side);
  bunk(side*1479.,-2240.,side);
  // Iron-banded casks and trestles at either end of the guardroom.
  for(int i=0;i<3;++i)
  {
   const double x=side*(1470.-i*121.),y=i==1?-1260.:-1158.;
   for(double turn:{0.,45.})
   {
    box(F::Wood,x,y,Floor,Floor+116.,95.,95.,turn);
    for(double h:{12.,88.}) box(F::Bars,x,y,Floor+h,Floor+h+13.,101.,101.,turn);
   }
  }
  for(double y:{-1634.,-1446.}) box(F::Wood,side*1220.,y,Floor,Floor+82.,93.,16.);
  box(F::Wood,side*1220.,-1540.,Floor+82.,Floor+97.,117.,249.);
  box(F::Plank,side*1210.,-1540.,Floor+97.,Floor+99.,68.,84.,14.);
  box(F::Bars,side*1215.,-1624.,Floor+97.,Floor+128.,15.,15.);
  box(F::Flame,side*1215.,-1624.,Floor+128.,Floor+139.,7.,7.);
  box(F::Wood,side*1086.,-1540.,Floor,Floor+45.,41.,165.);
 }

 // Past the breach, the masonry gives way to rough rock and cold crystal.
 // The last 160 cm are level, meeting the cave exactly at its 420 x 350 mouth.
 box(F::Stone,0.,-2675.,Floor+350.,Floor+394.,420.,90.);
 stairs(0.,420.,EscapeStart,EscapeEnd,Floor,CaveFloor,54,true);
 box(F::Paving,0.,(EscapeEnd+CaveY)*.5,CaveFloor-48.,CaveFloor,420.,EscapeEnd-CaveY);
 box(F::Stone,0.,(EscapeEnd+CaveY)*.5,CaveFloor+350.,CaveFloor+394.,420.,EscapeEnd-CaveY);
 for(double side:{-1.,1.})
 {
  box(F::Stone,side*234.,-3615.,CaveFloor-48.,Ceiling,48.,1970.);
  for(int rib=0;rib<6;++rib)
  {
   const double y=EscapeStart-120.-rib*284.,z=Floor+(Floor-CaveFloor)*(y-EscapeStart)/(EscapeStart-EscapeEnd);
   box(F::Trim,side*206.,y,z-35.,z+378.,26.,42.);
   box(F::Trim,side*195.,y,z+266.,z+313.,48.,60.);
   box(F::Trim,side*186.,y,z+312.,z+362.,71.,65.);
   if(side>0.)box(F::Vault,0.,y,z+254.,z+363.,414.,62.);
   if(rib<5)
   {
    const double drop=284.*(Floor-CaveFloor)/(EscapeStart-EscapeEnd);
    box(F::Hawser,side*178.,y-142.,z-drop+54.,z+119.,48.,306.);
   }
   if(rib<2 && side<0.) torch(-182.,y,z+207.,-18.,0.);
   if(rib>=2)
   {
    box(F::Rock,side*213.,y+61.,z-87.,z+198.+17.*rib,113.,182.);
    box(F::Rock,side*198.,y-37.,z+258.,z+403.,149.,222.);
    if((rib%2)==(side>0.)) emit(Part{F::Crystal,side*166.,y+46.,z+177.,20.,29.,94.,0.,side*27.});
   }
  }
 }
}
}
