#pragma once
#include "NavalPlan.h"

// Included after FleetPlan's vertex, finish and palette declarations.
// All deck fittings share the ship's existing mesh and material.
namespace FleetPlan
{
template<class Emit,class Rod>
void Ordnance(int number,Emit face,Rod rod)
{
 constexpr V iron{.054,.066,.083},black{.007,.008,.011};
 constexpr V brass=V{.60,.308,.065};
 const V timber=Oak*1.62+Pennants[number]*.11;
 for(double side:{-1.,1.})
 {
  // Rotate both in-plane axes together to preserve the winding on port.
  const V right=Along*side,out=Across*side;
  const auto plank=[&](V center,double width,double length,double back,double front,V color)
  {
   const V x=right*(width*.5),y=out*(length*.5);
   const V a=center-x-y,b=center+x-y,c=center+x+y,d=center-x+y;
   const V p=a+Up*back,q=b+Up*back,r=c+Up*front,s=d+Up*front;
   face(a,b,q,p,color,Timber);
   face(b,c,r,q,color,Timber);
   face(c,d,s,r,color,Timber);
   face(d,a,p,s,color,Timber);
   face(p,q,r,s,color*1.18,Timber);
   if(center.z>Deck) face(d,c,b,a,color*.68,Timber);
  };

  for(double station:NavalPlan::Stations)
  {
   const auto at=[&](double x,double y,double z)
   {
    return V{station,0,Deck}+right*x+out*y+Up*z;
   };
   // Sloping oak cheeks, transoms, bronze axle ends and four timber trucks.
   for(double sign:{-1.,1.}) plank(at(sign*26.,187.,14.),11.,116.,31.,67.,timber);
   for(double y:{151.,225.})
   {
    const double h=y<200.?34.:45.;
    plank(at(0.,y,16.),42.,18.,h,h,Oak);
    rod(at(-46.,y,16.),at(46.,y,16.),5.4,brass,6);
    for(double sign:{-1.,1.})
     rod(at(sign*31.,y,16.),at(sign*43.,y,16.),16.,Oak*.72,8,1.,Timber);
   }
   rod(at(-35.,205.,74.),at(35.,205.,74.),8.,brass,6);

   // Revolve one continuous profile up to the lip and back into the dark
   // recess. Short gold hoops break up the longer blackened iron sections.
   struct Ring {double y,r;V paint;};
   const Ring profile[]={{133,6,brass},{142,10,iron},{149,21,brass},{157,22,iron},
    {160,20,iron},{199,18,brass},{201,20,brass},{209,20,iron},{211,18,iron},
    {288,15,brass},{294,16.5,iron},{325,16,iron},{NavalPlan::Lip,21,brass},{NavalPlan::Lip,10,black},{322,10,black}};
   constexpr int last=int(sizeof(profile)/sizeof(*profile))-1;
   const auto center=[&](int i)
   {
    const double y=profile[i].y;
    return at(0.,y,NavalPlan::Height+.10*(y-NavalPlan::Lip));
   };
   V rim[8];
   for(int i=0;i<8;++i)
   {
    const double a=i*.7853981633974483;
    rim[i]=right*std::cos(a)+Up*std::sin(a);
   }
   const auto point=[&](int i,int j){return center(i)+rim[j]*profile[i].r;};
   for(int j=0;j<8;++j)
   {
    const int k=(j+1)%8;
    for(int i=0;i<last;++i)
     face(point(i,j),point(i+1,j),point(i+1,k),point(i,k),profile[i].paint,Hardware);
    face(center(0),point(0,j),point(0,k),point(0,k),brass,Hardware);
    face(center(last),point(last,k),point(last,j),point(last,j),black,Hardware);
   }
  }

  // Two nested rows of dark iron shot in a raised oak tray, with the
  // upper pair resting in the hollows between the six lower balls.
  const V tray{-80.,side*150.,Deck};
  plank(tray,70.,50.,7.,7.,Oak*.61);
  for(double sign:{-1.,1.})
  {
   plank(tray+right*(sign*32.5)+Up*7.,5.,50.,11.,11.,timber);
   plank(tray+out*(sign*22.5)+Up*7.,60.,5.,11.,11.,timber);
  }
  const auto shot=[&](V p)
  {
   constexpr double a=6.02,b=9.74;
   constexpr V v[]={{-a,b,0},{a,b,0},{-a,-b,0},{a,-b,0},{0,-a,b},{0,a,b},
                    {0,-a,-b},{0,a,-b},{b,0,-a},{b,0,a},{-b,0,-a},{-b,0,a}};
   constexpr int triangles[][3]={{0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},
    {1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},
    {3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}};
   for(const auto& f:triangles)
    face(p+v[f[0]],p+v[f[1]],p+v[f[2]],p+v[f[2]],iron,Hardware);
  };
  for(double sign:{-1.,1.})
  {
   for(int i=-1;i<=1;++i) shot(tray+Along*(19.5*i)+Across*(sign*9.75)+Up*16.74);
   shot(tray+Along*(sign*9.75)+Up*30.5);
  }
 }
}
}
