#pragma once
#include <cmath>
#include <initializer_list>
#include "CrewPlan.h"

// Ship space is in centimetres, +X to the bow, zero at the waterline.
// The route planner already keeps a 19 m hull clear of the sea bed.
namespace FleetPlan
{
constexpr double Deck=139.;
constexpr int Merchant=8;
struct V
{
 double x,y,z;
 V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
 V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
 V operator*(double s) const { return {x*s,y*s,z*s}; }
 V cross(V b) const { return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x}; }
 double squared() const { return x*x+y*y+z*z; }
 V unit() const { return *this*(1./std::sqrt(squared())); }
};
constexpr V Up{0,0,1}, Along{1,0,0}, Across{0,1,0};
constexpr V Oak{.149,.054,.019}, Pitch{.037,.022,.016}, Gilt{.76,.40,.087};
constexpr V Linen{.86,.77,.58}, Amber{1.,.54,.13};
constexpr V BlackSail{.016,.019,.026},Crimson{.53,.019,.012};
constexpr V Pennants[]={BlackSail,{.082,.27,.16},{.40,.022,.026},{.045,.052,.068},
                        {.022,.22,.23},{.29,.058,.17},{.52,.145,.04},{.034,.18,.37},{.19,.061,.30}};
enum Finish { Timber, Cloth, Hardware, Lantern };
struct Beam { double aft,fore,halfWidth; };
constexpr Beam Footing[]={{-870.,-575.,186.},{-575.,490.,237.},{490.,730.,168.},{730.,853.,79.}};

inline constexpr bool Carrack(int number){return number==0 || number==4 || number==5;}
inline constexpr bool Patrol(int number){return number==2 || number==3;}
inline constexpr double Stern(int number){return Carrack(number)?431.:Patrol(number)?392.:348.;}
inline constexpr double Bow(int number){return Carrack(number)?321.:Patrol(number)?357.:262.;}

// One rope ladder on the starboard half of the transom. Offset it by one
// gallery bay so a swimmer clears the rudder and the mizzen on the way up.
constexpr double LadderX=-944., LadderY=90.4, LadderHalfGate=56.;
constexpr double LadderLow=LadderY-LadderHalfGate, LadderHigh=LadderY+LadderHalfGate;
constexpr double LadderRiseEnd=.76;
inline constexpr double LadderRungStep(int /*ship*/){return 30.;} // world cm
inline constexpr double LadderTime(int ship,double scale)
{
 return (Stern(ship)*scale+100.)/(180.*LadderRiseEnd);
}

// Return the capsule centre in ship space. The hull scales, the hero does
// not. Climb outside the overhang until both feet clear the sill, then step
// forward onto the actual raised collision deck, clear of the mast. Use the
// same curve in reverse to descend. Clamp the ends for the last tick.
inline V LadderPath(int ship,double progress,double scale,double halfHeight,double radius)
{
 const double x=LadderX-(radius+5.)/scale;
 const double landing=Stern(ship)+(halfHeight+2.)/scale;
 const double crest=landing+10./scale;
 if(progress<=0.) return {x,LadderY,0.};
 if(progress>=1.) return {-805.,LadderY,landing};
 if(progress<LadderRiseEnd)
 {
  const double t=progress/LadderRiseEnd;
  // Slow into the turn without making the entire climb ease in and out.
  const double lift=t<.9?t:.95-5.*(1.-t)*(1.-t);
  return {x,LadderY,crest*(lift/.95)};
 }
 const double t=(progress-LadderRiseEnd)/(1.-LadderRiseEnd);
 const double step=t*t*(3.-2.*t);
 return {x+(-805.-x)*step,LadderY,crest-(10./scale)*step};
}
}

#include "MedievalRig.h"
#include "MedievalGuns.h"

namespace FleetPlan
{
// One indexed surface per ship. A repeated fourth corner denotes a triangle.
template<class Emit>
void Build(int number,Emit face)
{
 const bool patrol=Patrol(number),flagship=number==0;
 const V dye=Pennants[number];

 const auto rod=[&](V a,V b,double r,V paint,int sides=4,double taper=1.,Finish finish=Hardware)
 {
  const V axis=(b-a).unit();
  const V u=axis.cross(std::abs(axis.z)>.92?Across:Up).unit()*r,v=axis.cross(u);
  const auto rim=[&](int i)
  {
   const double t=6.283185307179586*i/sides;
   return u*std::cos(t)+v*std::sin(t);
  };
  for(int i=0;i<sides;++i)
  {
   const V p=rim(i),q=rim(i+1);
   face(a+p,a+q,b+q*taper,b+p*taper,paint,finish);
  }
  // Triangulate each end from the first rim point. Two fewer triangles
  // per cap leave room for the ladder without increasing the mobile budget.
  if(sides>=6)
   for(int i=1;i<sides-1;++i)
   {
    const V p=rim(i),q=rim(i+1);
    face(a+u,a+q,a+p,a+p,paint,finish);
    face(b+u*taper,b+p*taper,b+q*taper,b+q*taper,paint,finish);
   }
 };

 // A deep, clinker-built belly and rising ends. The old waterline and
 // keel envelope are unchanged so existing shallows and docks still fit.
 struct Frame {double x,width,depth,rise;};
 constexpr Frame stations[]={{-897,175,68,105},{-765,224,121,74},{-575,249,162,42},
  {-470,266,177,17},{-243,277,194,4},{-127,279,198,0},{0,280,201,0},{177,276,192,2},
  {293,268,182,7},{510,243,152,27},{688,191,117,56},{807,135,83,91},{886,66,56,136},{941,6,34,191}};
 constexpr int count=sizeof(stations)/sizeof(Frame);
 const auto hull=[](Frame f,int tier,double side)
 {
  const double widths[]={.055,.54,.864,.985,1.,1.012,1.012,1.,.985};
  const double levels[]={-f.depth,-.81*f.depth,-.43*f.depth,0.,34.,69.,104.,Deck,Deck+102.+f.rise};
  return V{f.x,side*f.width*widths[tier],levels[tier]};
 };
 const auto rail=[&](double x,double side)
 {
  int i=1;
  while(i<count-1 && stations[i].x<x) ++i;
  const Frame a=stations[i-1],b=stations[i];
  const double t=(x-a.x)/(b.x-a.x);
  return hull(a,8,side)*(1.-t)+hull(b,8,side)*t;
 };
 const V iron{.065,.064,.055},cedar{.322,.133,.042},wax{.47,.25,.097};
 const V planking=flagship?BlackSail*1.65:Oak,cap=flagship?Gilt:cedar;
 const V wood[]={Pitch,Oak*.5,Oak*.77,planking,planking*1.35,planking*.93,flagship?Crimson*.58:cedar,planking};
 // Planks and beams are closed solids. Separate finishes keep grain on
 // the wood while the painted trim and iron strapping remain uninterrupted.
 const auto block=[&](V p,V size,V color,Finish finish=Timber)
 {
  const V a=Along*(size.x*.5),b=Across*(size.y*.5),c=Up*(size.z*.5);
  face(p-a-b+c,p+a-b+c,p+a+b+c,p-a+b+c,color,finish);
  face(p-a+b-c,p+a+b-c,p+a-b-c,p-a-b-c,color,finish);
  for(double s:{-1.,1.})
  {
   const V q=p+a*s,r=p+b*s;
   face(q-b*s-c,q+b*s-c,q+b*s+c,q-b*s+c,color,finish);
   face(r+a*s-c,r-a*s-c,r-a*s+c,r+a*s+c,color,finish);
  }
 };
 // A heater shield, with a central fold, contrasting quarters and metal edging.
 const auto arms=[&](V at,V normal,double r,int variant)
 {
  const V u=Up.cross(normal)*r,v=Up*r;
  const V rim[]={v*.99,u*.84+v*.99,u*.78-v*.24,u*.50-v*.78,v*(-1.15),
                 u*(-.50)-v*.78,u*(-.78)-v*.24,u*(-.84)+v*.99};
  const V boss=at+normal*(r*.28);
  for(int j=0;j<8;++j)
  {
   const V a=rim[j],b=rim[(j+1)%8];
   const V left=at+a*.87+normal*(r*.033),right=at+b*.87+normal*(r*.033);
   face(at+b,at+a,left,right,Gilt,Hardware);
   const V panel=(j/2+variant)%2?dye:(flagship?Crimson:patrol?Linen:Gilt);
   face(boss,right,left,left,panel,Hardware);
  }
 };
 for(int i=0;i<count;++i)
 {
  const Frame a=stations[i];
  const V port=hull(a,7,-1.),star=hull(a,7,1.);
  if(i==0 || i==count-1)
  {
   const double sign=i?1.:-1.;
   for(int j=0;j<8;++j)
    face(hull(a,j,-sign),hull(a,j,sign),hull(a,j+1,sign),hull(a,j+1,-sign),wood[j],Timber);
  }
  if(i==count-1) break;
  const Frame b=stations[i+1];
  face(port,hull(b,7,-1.),hull(b,7,1.),star,wax,Timber);
  face(hull(a,0,1.),hull(b,0,1.),hull(b,0,-1.),hull(a,0,-1.),Pitch,Hardware);
  for(double side:{-1.,1.})
  {
   const Frame l=side>0?a:b,r=side>0?b:a;
   // Each strake overlaps the one below and returns into the next seam.
   for(int j=0;j<7;++j)
   {
    const V lip=j<3?V{0,0,0}:Across*(side*6.);
    const V p=hull(l,j,side),q=hull(r,j,side);
    face(p+lip,hull(l,j+1,side),hull(r,j+1,side),q+lip,wood[j],Timber);
    if(j>=3) face(p,q,q+lip,p+lip,Pitch,Hardware);
   }
   const V p=hull(l,7,side),q=hull(r,7,side),t=hull(l,8,side),u=hull(r,8,side);
   rod(p,q,11.,Pitch);
   const bool opening=i==4 || i==7;
   const V top=opening?p+Up*39.:t,end=opening?q+Up*39.:u;
   face(p,top,end,q,planking,Timber);
   rod(top,end,8.,cap);
   rod(p,top,7.,Pitch);
   if(!opening)
   {
    rod(p+Up*27.,q+Up*27.,5.,flagship?Gilt:dye);
    if(i>=3 && i<=8)
    {
     const V n=(q-p).cross(Up).unit()*(-1.);
     arms((t+u)*.5-Up*49.+n*13.,n,38.,i);
    }
   }
  }
 }
 // Raised aftercastle and forecastle. Splayed walls, outer braces,
 // projecting galleries and parapets distinguish the patrols from traders.
 for(int which=0;which<2;++which)
 {
  const bool aft=which==0;
  const double sign=aft?-1.:1.,inner=aft?523.:542.,outer=aft?930.:889.;
  const double z=aft?Stern(number):Bow(number);
  const double w1=aft?244.:222.,w2=aft?226.:116.;
  const V nearEdge=Along*(sign*inner)+Up*z,farEdge=Along*(sign*outer)+Up*z;
  const V a=nearEdge-Across*(sign*w1),b=farEdge-Across*(sign*w2);
  const V c=farEdge+Across*(sign*w2),d=nearEdge+Across*(sign*w1);
  face(a,b,c,d,wax,Timber);
  const V rim[]={a,b,c,d};
  for(int j=0;j<4;++j)
  {
   const V l=rim[j],r=rim[(j+1)%4],n=(r-l).cross(Up).unit();
   const V baseL=V{l.x*.965,l.y*.72,Deck},baseR=V{r.x*.965,r.y*.72,Deck};
   face(baseL,baseR,r,l,planking,Timber);
   const int bays=j==3?5:(aft?5:4);
   const bool transom=aft && j==1;
   // Cut the sill, rails and adjacent timber panels at the same jambs as
   // the collision boxes. The other four bays retain their rail and trim.
   const auto edge=[&](V start,V end,int k)
   {
    const double t=transom && (k==1 || k==2)
      ? (l.y-(k==1?LadderHigh:LadderLow))/(l.y-r.y) : k/double(bays);
    return start+(end-start)*t;
   };
   const auto beam=[&](V from,V to)
   {
    rod(from,to,14.,Pitch);
    rod(from-Up*19.,to-Up*19.,7.,cap);
   };
   if(transom)
   {
    beam(l,edge(l,r,1));
    beam(edge(l,r,2),r);
   }
   else beam(l,r);
   const double height=patrol?117.:aft?103.:86.;
   for(int k=0;k<bays;++k)
   {
    const V p=edge(l,r,k),q=edge(l,r,k+1);
    if(transom && k==1)
    {
     rod(p,p+Up*height,7.,Pitch);
     continue;
    }
    const V foot=edge(baseL,baseR,k);
    if(j!=3)
    {
     rod(foot,p,8.,Pitch);
     rod(foot*.48+p*.52,p+n*28.,6.,cap);
     rod(p+n*28.,q+n*28.,7.,flagship?Crimson:Oak);
    }
    if(j==3 && k==2) continue;
    const V top=p+Up*height,end=q+Up*height;
    rod(p,top,7.,Pitch);
    if(patrol)
    {
     face(p,q,q+Up*60.,p+Up*60.,Oak,Timber);
     const V s=p*.33+q*.67;
     face(p+Up*60.,s+Up*60.,s+Up*height,top,cedar,Timber);
     rod(top,s+Up*height,7.,dye);
    }
    else
    {
     face(p,q,end,top,(k%2 && aft)?planking*1.3:planking,Timber);
     rod(top,end,9.,cap);
     rod(top-Up*19.,end-Up*19.,6.,flagship?Crimson:dye);
    }
    if(j!=3 && (k%2==0 || j==1))
     arms((p+q)*.5+Up*(patrol?54.:45.)+n*12.,n,patrol?31.:34.,number+j+k);
    if(!aft || j==3 || k==0 || k==bays-1) continue;
    // Lancets with dark oak mullions beneath the projecting stern gallery.
    const auto middle=(p+q)*.5-Up*92.+n*6.;
    const V v=(q-p)*.22;
    const V peak=middle+Up*49.;
    face(middle-v-Up*34.,middle+v-Up*34.,middle+v+Up*20.,middle-v+Up*20.,Amber*.47,Lantern);
    face(middle-v+Up*20.,middle+v+Up*20.,peak,peak,Amber*.47,Lantern);
    rod(middle-v+Up*20.,peak,4.,Pitch);
    rod(middle+v+Up*20.,peak,4.,Pitch);
    rod(middle-Up*34.,peak,3.,Pitch);
    rod(middle-v,middle+v,3.,Pitch);
   }
  }
  // A narrow centre ladder leaves the steering position on the open deck.
  const V sill=nearEdge-Along*(sign*8.);
  const V foot=sill-Along*(sign*61.)-Up*(z-Deck);
  for(double s:{-1.,1.}) rod(foot+Across*(s*37.),sill+Across*(s*37.),6.,cedar);
  for(int k=1;k<9;++k)
  {
   const V rung=foot+(sill-foot)*(k/9.);
   rod(rung-Across*37.,rung+Across*37.,5.,wax);
  }
 }
 // Two pale hemp falls with contrasting oak treads. Scale the fittings
 // inversely to the hull so the double-size flagship gets twice the rungs,
 // not twice the step or grip span. The lowest tails stay in the water.
 const double size=CrewPlan::scale(number);
 const V ladder{LadderX,LadderY,Stern(number)},hemp{.69,.47,.23};
 for(double side:{-1.,1.})
 {
  const V eye=ladder+Across*(side*34./size);
  const V cleat{-930.,LadderY+side*LadderHalfGate,Stern(number)+32./size};
  rod({eye.x,eye.y,-22./size},eye,3.6/size,hemp,5);
  rod(eye,cleat,3.6/size,hemp,5);
  for(double turn:{-4.,4.})
  {
   const V knot=cleat+Up*(turn/size);
   rod(knot-Up*(3./size),knot+Up*(3./size),8.,hemp,5);
  }
 }
 for(double drop=15.;drop<=Stern(number)*size+18.;drop+=LadderRungStep(number))
 {
  const V rung=ladder-Up*(drop/size);
  rod(rung-Across*(34./size),rung+Across*(34./size),4./size,wax,4,1.,Timber);
 }
 // Sternpost rudder and side tiller. Keep the steering capsule on the
 // original deck and outside the tiller's sweep.
 block({-915.,0.,90.},{28.,18.,228.},Pitch);
 block({-922.,0.,31.},{46.,27.,107.},Oak);
 rod({-518,91,224},{-298,91,244},9.,cedar,8,.65);
 for(double s:{-1.,1.})
 {
  const V at{-930.,s*226.,Stern(number)+106.};
  rod(at-Up*105.,at+Up*26.,8.,Pitch);
  rod(at+Up*25.,at+Up*71.,20.,Amber,6,1.,Lantern);
  rod(at+Up*71.,at+Up*91.,26.,iron,6,.08);
  for(double h:{-16.,16.}) rod(at+Across*h+Up*25.,at+Across*h+Up*71.,3.,Pitch);
 }
 // Heavy rising stem, iron bands and a short bowsprit for the forestay.
 const V prow{957,0,469},spar{1160,0,509};
 rod({908,0,106},prow,19.,cedar,8,.71);
 rod({673,0,Bow(number)+61.},spar,14.,Oak,8,.46);
 for(int j=0;j<4;++j)
 {
  const V p=prow+(V{908,0,106}-prow)*(.07+.13*j);
  rod(p-Up*7.,p+Up*7.,18.,iron,8);
 }
 // A grated hatch ahead of the mast.
 face({95,-76,140},{310,-76,140},{310,76,140},{95,76,140},Pitch,Hardware);
 for(int i=-4;i<=4;++i) rod({95,i*18.,144},{310,i*18.,144},6.,Oak);
 for(double x:{95.,198.,310.}) rod({x,-78,147},{x,78,147},7.,Oak);
 Ordnance(number,face,rod);
 Rig(number,face,rod,rail);
}
}
