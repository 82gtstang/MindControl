#pragma once
#include "RavenUnder.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace RavenCave
{
using namespace RavenUnder;

// Cross sections in local centimetres. Distance increases along -Y. Swing
// west of Blackroot's ramp, then east around the entire Drakefire vault.
struct Section {double distance,x,z,half,vault;};
inline constexpr Section Route[]={
 {4600,0,-2000,210,350}, {5200,0,-2000,210,350},
 {7050,-705,-2170,354,505}, {9100,-1080,-2420,475,650},
 {10800,-610,-2420,764,854}, {12100,220,-2430,511,570},
 {14350,1470,-2660,372,503}, {16050,2920,-2740,446,475},
 {18150,5530,-2830,531,650}, {20900,8500,-2830,546,625},
 {23150,9450,-2930,369,522}, {24600,8560,-3140,383,575},
 {27100,7400,-3140,781,1040}, {28500,7380,-3140,958,1180},
 {30100,7970,-3140,714,1020}, {32200,9060,-2940,420,525},
 {34800,8210,-2880,456,474}, {37050,5710,-2680,489,578},
 {39400,3820,-2540,410,490}, {41600,2230,-2540,784,725},
 {43200,2230,-2540,980,920}, {44800,2230,-2540,765,756},
 {47200,-370,-2670,528,604}, {49500,-2090,-2470,401,572},
 {52000,-2210,-2330,364,476}, {53700,-680,-2190,442,494},
 {55600,360,-2020,465,552}, {57200,720,-1960,632,731},
 {59000,380,-1780,528,688}, {61500,0,-1145,310,466},
 {65300,0,318,300,446}, {66500,0,780,300,460}, {68000,0,780,300,460}
};
inline constexpr int Sections=sizeof(Route)/sizeof(*Route);
inline constexpr double StartY=-4600., ExitY=-68000., ExitZ=780.;
inline constexpr double Degrees=57.29577951308232;

inline Section Between(Section a,Section b,double t)
{
 return {a.distance+(b.distance-a.distance)*t,a.x+(b.x-a.x)*t,
         a.z+(b.z-a.z)*t,a.half+(b.half-a.half)*t,a.vault+(b.vault-a.vault)*t};
}
inline Section At(double y)
{
 const double d=-y;
 if(d<=Route[0].distance) return Route[0];
 for(int i=1;i<Sections;++i)
  if(d<=Route[i].distance)
  {
   const auto& a=Route[i-1];
   return Between(a,Route[i],(d-a.distance)/(Route[i].distance-a.distance));
  }
 return Route[Sections-1];
}
inline double CenterX(double y){return At(y).x;}
inline double FloorZ(double y){return At(y).z;}
inline double HalfWidth(double y){return At(y).half;}
inline bool Inside(double x,double y,double z)
{
 if(y>StartY+65. || y<ExitY-65.) return false;
 const Section p=At(y);
 return std::abs(x-p.x)<=p.half+115. && z>=p.z-100. && z<=p.z+p.vault+25.;
}

template<class Emit>
inline void Build(Emit emit)
{
 using F=Finish;
 const auto part=[&](F kind,double x,double y,double z,double dx,double dy,double dz,
                     double yaw=0.,double pitch=0.,double roll=0.)
 {
  emit(Part{kind,x,y,z,dx,dy,dz,yaw,pitch,roll});
 };
 // Each cross-section has a single elevation across it. The sloped top
 // faces line up exactly even where the tunnel changes width and heading.
 // Carve the walls separately, so there are no risers at outside corners.
 int bay=0;
 for(int i=1;i<Sections;++i)
 {
  const Section a=Route[i-1],b=Route[i];
  const double run=b.distance-a.distance,dz=b.z-a.z;
  const double angle=std::atan2(dz,run);
  const int count=int(std::ceil(std::hypot(run,b.x-a.x)/470.));
  const double length=std::hypot(run,dz)/count;
  for(int j=0;j<count;++j,++bay)
  {
   const auto p=Between(a,b,double(j)/count),q=Between(a,b,double(j+1)/count);
   const auto m=Between(p,q,.5);
   const double left=std::min(p.x-p.half,q.x-q.half),right=std::max(p.x+p.half,q.x+q.half);
   const double span=q.distance-p.distance;
   const bool first=i==1,portal=p.distance>=65300.,open=p.distance>=66500.;
   const double bottom=std::min(p.z,q.z)-58.,ceiling=std::max(p.z,q.z)+std::min(p.vault,q.vault);
   // The buried shell overlaps at every joint. The last 15 m open to
   // daylight, with the retaining walls tapering off into the hillside.
   const double top=open?1450.-(p.distance-66500.)*(670./1500.):
                       portal?1380.+(q.distance-65300.)*(70./1200.):ceiling+310.;
   part(F::Paving,(right+left)*.5,-m.distance-22.*std::sin(angle),m.z-22.*std::cos(angle),
        length,right-left+100.,44.,-90.,angle*Degrees);
   if(!open)
    part(F::Stone,(right+left)*.5,-m.distance,(ceiling+top)*.5,
         right-left+200.,span,top-ceiling);
   for(double side:{-1.,1.})
   {
    const double x0=p.x+side*p.half,x1=q.x+side*q.half;
    const double dx=x1-x0,len=std::hypot(span,dx);
    const double nx=side*span/len,ny=side*dx/len;
    const double yaw=std::atan2(-span,dx)*Degrees;
    const double x=(x0+x1)*.5,y=-m.distance;
    part(F::Stone,x+nx*64.,y+ny*64.,(top+bottom)*.5,len+(first || open?0.:88.),128.,top-bottom,yaw);
    if(first || m.distance<5650.)continue;

    // Lapped basalt beds. Use solid rounded rock for every exposed outcrop.
    const double phase=bay*2.399963+side*1.714;
    const double ripple=std::sin(phase),tilt=std::sin(phase*2.7);
    const double height=open?(top-m.z)*.76:m.vault*(.56+.16*ripple);
    const double depth=open?184.:172.+58.*ripple;
    part(F::Rock,x+nx*18.,y+ny*18.,m.z+height*.31,len*(1.34+.13*tilt),depth,height,yaw,
         open?0.:angle*Degrees-6.*tilt,8.*ripple);
    if(!open && !portal)
    {
     part(F::Rock,x+nx*29.,y+ny*29.,m.z+m.vault*.79,len*1.52,
          255.+70.*tilt,m.vault*.72,yaw,angle*Degrees+6.*ripple,13.*tilt);
     // Sloping shelves and hanging teeth interrupt the crown of the arch.
     if((bay+(side>0.?1:0))%3==0 && m.distance>6150.)
     {
      const double hang=std::max(40.,std::min(m.vault-332.,m.vault*(.19+.18*tilt)));
      const double toothX=m.x+side*m.half*(.52+.15*ripple);
      part(F::Rock,toothX,y,ceiling-hang*.25,112.,149.,hang*1.44,yaw,5.*tilt);
      part(F::Rock,toothX+12.*tilt,y-9.,ceiling-hang*.74,50.,54.,hang*.8,yaw,-6.*ripple);
     }
    }
   }
   if(!open && !first && !portal)
    part(F::Rock,m.x,-m.distance,ceiling+39.,length*1.55,
         2.14*m.half,156.+47.*std::sin(bay*1.76),-90.,angle*Degrees,3.8*std::cos(bay*1.4));
  }
 }

 // Crystal veins are recessed into the stone. Spacing matches the light
 // stations, with the longest facet angled towards the way out.
 const auto vein=[&](double x,double y,double z,double side,double scale)
 {
  part(F::Rock,x+side*16.*scale,y,z+18.*scale,105.*scale,136.*scale,76.*scale,side*23.);
  for(int k=-1;k<=1;++k)
  {
   const double height=(k==0?127.:k<0?82.:62.)*scale;
   part(F::Crystal,x+side*k*17.*scale,y+31.*k*scale,z+height*.49,
        17.*scale,18.*scale,height,k*34.,-side*(14.+k*8.),23.-k*17.);
  }
 };
 int marker=0;
 for(double d=5450.;d<65300.;d+=1700.,++marker)
 {
  const auto s=At(-d);
  const double side=(marker%2)?-1.:1.;
  const double offset=std::max(187.,std::min(s.half-104.,409.));
  vein(s.x+side*offset,-d,s.z,side,std::min(.86,s.half/385.));
 }

 // Broken masonry at the buried postern gives way to natural stone.
 for(double d:{4750.,5840.,7070.})
 {
  const auto s=At(-d);
  for(double side:{-1.,1.})
  {
   const double x=s.x+side*(s.half-15.);
   part(F::Stone,x,-d,s.z+171.,66.,94.,352.);
   part(F::Trim,x,-d,s.z+303.,111.,129.,33.);
   part(F::Trim,x,-d,s.z+36.,96.,128.,79.);
  }
  part(F::Stone,s.x,-d,s.z+350.,2.*s.half,118.,63.);
 }

 // Stone pillars in the first chamber. In the deep grotto the calcite
 // columns grow from both ends of the vault around a luminous geode.
 for(double d:{10020.,10950.,26570.,27950.,29200.,29900.,56500.,57800.})
 {
  const auto s=At(-d);
  for(double side:{-1.,1.})
  {
   const double x=s.x+side*s.half*(.66+.09*std::sin(d*.03+side));
   const double lean=std::sin(d*.047+side)*39.;
   part(F::Rock,x,-d,s.z+s.vault*.25,236.,261.,s.vault*.72,23.*side,lean*.17);
   part(F::Rock,x+lean,-d,s.z+s.vault*.65,186.,178.,s.vault*.83,-41.*side,-lean*.19);
   part(F::Rock,x+lean*1.2,-d+26.,s.z+s.vault*.91,313.,322.,s.vault*.37,27.);
   if(d>26000. && d<31000.)vein(x-side*102.,-d-85.,s.z,side,1.52);
  }
 }

 // A level mining gallery, with buried cross ties, iron straps and
 // transverse timber frames. The floor underneath remains continuous.
 for(int i=0;i<31;++i)
 {
  const double d=41700.+100.*i;
  part(F::Plank,2230.,-d,-2545.,451.+15.*std::sin(double(i)),96.,14.,.6*std::sin(3.1*i));
  if(i%6!=0)continue;
  for(double side:{-1.,1.})
  {
   const double x=2230.+side*281.;
   part(F::Wood,x,-d,-2270.,56.,65.,559.);
   for(double z:{-2470.,-2090.}) part(F::Bars,x,-d,z,63.,71.,39.);
   part(F::Plank,x-side*68.,-d,-2105.,243.,52.,38.,0.,-side*42.);
   if(i%12==0)
   {
    part(F::Bars,x+side*44.,-d,-2280.,104.,35.,22.);
    part(F::Flame,x+side*78.,-d,-2240.,24.,27.,61.);
   }
  }
  part(F::Wood,2230.,-d,-2000.,704.,87.,75.);
 }

 // A weathered lintel frames daylight at the hillside mouth.
 for(double side:{-1.,1.})
 {
  part(F::Rock,side*363.,-66540.,999.,330.,428.,664.,side*6.);
  part(F::Rock,side*391.,-66753.,882.,266.,451.,327.,side*31.);
 }
 part(F::Rock,0.,-66517.,1320.,967.,381.,343.,5.);
}
}
