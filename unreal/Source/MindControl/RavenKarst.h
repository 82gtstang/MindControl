#pragma once
#include "RavenUnder.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

// Local centimetres. Each visible outcrop is contained by an oriented collision
// envelope from the route plan. The same surfaces can be sampled without UE.
namespace RavenKarst
{
using RavenUnder::Part;
using F=RavenUnder::Finish;
constexpr double Tau=6.283185307179586;
struct Pt
{
 double x,y,z;
 Pt operator+(Pt q) const {return {x+q.x,y+q.y,z+q.z};}
 Pt operator-(Pt q) const {return {x-q.x,y-q.y,z-q.z};}
 Pt operator*(double k) const {return {x*k,y*k,z*k};}
 double Dot(Pt q) const {return x*q.x+y*q.y+z*q.z;}
 Pt Cross(Pt q) const {return {y*q.z-z*q.y,z*q.x-x*q.z,x*q.y-y*q.x};}
};
struct Frame
{
 Pt origin,u,v,w;
 explicit Frame(const Part& p)
 {
  const double a=p.yaw*Tau/360.,b=p.pitch*Tau/360.,c=p.roll*Tau/360.;
  const double cy=std::cos(a),sy=std::sin(a),cp=std::cos(b),sp=std::sin(b),cr=std::cos(c),sr=std::sin(c);
  origin={p.x,p.y,p.z};
  u={cp*cy,cp*sy,sp};
  v={sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp};
  w={-cr*sp*cy-sr*sy,cy*sr-cr*sp*sy,cr*cp};
 }
 Pt World(Pt p) const{return origin+u*p.x+v*p.y+w*p.z;}
};

struct Tint
{
 std::uint8_t r,g,b,finish;
 Tint Shade(double t) const
 {
  const auto scale=[t](double a){return static_cast<std::uint8_t>(std::clamp(t*a+.5,0.,255.));};
  return {scale(r),scale(g),scale(b),finish};
 }
};
constexpr Tint Slate{122,119,111,8},Ashlar{121,115,106,24},Lime{157,146,127,8},
  Oak{107,65,39,56},Iron{74,73,71,200},Rust{101,69,48,200},Straw{173,138,83,86};
struct Grain
{
 std::uint32_t state;
 explicit Grain(const Part& p)
 {
  state=static_cast<std::uint32_t>(std::abs(p.x)*7.+std::abs(p.y)*29.+std::abs(p.z)*61.)+
        static_cast<std::uint32_t>(p.x<0.?617:2219);
 }
 double Next()
 {
  state=1664525u*state+1013904223u;
  return (state>>8)/16777216.;
 }
};

template<class Sink>
struct Surface
{
 const Part& piece;
 Frame frame;
 Grain grain;
 Sink& write;
 Surface(const Part& p,Sink& output):piece(p),frame(p),grain(p),write(output){}
 void Tri(Pt a,Pt b,Pt c,Tint t)
 {
  write(frame.World(a),frame.World(b),frame.World(c),t);
 }
 void Quad(Pt a,Pt b,Pt c,Pt d,Tint t)
 {
  Tri(a,b,c,t);Tri(c,d,a,t);
 }
 // Bounds with irregular struck corners, thin bedding seams and independent
 // fracture planes above and below. Long ceiling slabs expose their broken
 // underside rather than an extruded vertical profile.
 void Ledge()
 {
  const double X=piece.dx*.5,Y=piece.dy*.5,Z=piece.dz*.5;
  const bool roof=piece.dy>340. && piece.dx>500. && piece.dz<245.;
  const bool pendant=(piece.dx==112. && piece.dy==149.) || (piece.dx==50. && piece.dy==54.);
  const bool stack=piece.dz>1.8*std::max(piece.dx,piece.dy);
  const double shift=grain.Next()*.35-.225;
  const double levels[]={-1.,-.72,shift,shift+.083,.76,1.};
  const double overhang[]={.68,.97,.91,.796,.98,.721};
  const double karst[]={.024,.265,.408,.584,.886,1.};
  const double strata[]={.71,.84,.575,.93,1.04,.94};
  const Tint bed=pendant ? Tint{159,149,130,8} :
    (grain.Next()>.43?Slate:Tint{114,114,115,8});
  const double brightness=.87+.22*grain.Next();
  const int sides=12;
  Pt ring[6][sides];
  const double slopeX=.058*(grain.Next()-.5),slopeY=.09*(grain.Next()-.5);
  const double spin=grain.Next()*Tau;
  for(int j=0;j<sides;++j)
  {
   // Six-sided column joints break into secondary flutes. Large beds are
   // roughly quadrangular, preserving the overlap along each gallery wall.
   const double a=spin+(j+.24*(grain.Next()-.5))*Tau/sides;
   const double ax=std::cos(a),ay=std::sin(a);
   const double r=(stack||pendant?1.:1./std::max(std::abs(ax),std::abs(ay)))*
                  (.89+.11*grain.Next());
   const double x=r*ax,y=r*ay;
   const double escarpment=.22*(grain.Next()-.5)+slopeX*x+slopeY*y;
   for(int i=0;i<6;++i)
   {
    const double profile=pendant?karst[i]:overhang[i];
    const double radius=profile*(.87+.13*grain.Next());
    const double z=levels[i]+(i==0?.12*grain.Next():i==5?-.12*grain.Next():escarpment);
    ring[i][j]={X*x*radius,Y*y*radius,Z*z};
   }
  }
  const Pt base={0.,0.,Z*(roof?-.98:-.963)},top={0.,0.,Z*.965};
  for(int j=0;j<sides;++j)
  {
   const int next=(j+1)%sides;
   const double fault=brightness*(.91+.125*grain.Next());
   Tri(base,ring[0][next],ring[0][j],bed.Shade(fault*(roof?.86:.63)));
   Tri(top,ring[5][j],ring[5][next],bed.Shade(fault));
   for(int i=0;i<5;++i)
   {
    const Tint layer=(i==2 && grain.Next()<.19)?Lime:bed;
    const double tone=pendant?(.9+.037*i):strata[i];
    Quad(ring[i][j],ring[i][next],ring[i+1][next],ring[i+1][j],layer.Shade(tone*fault));
   }
  }
 }
 // Prismatic quartz keeps the navigation lights along the route and on
 // both jambs of the moving stone. The flames have a bent, split silhouette.
 void Prism()
 {
  const bool fire=piece.kind==F::Flame;
  const double x=piece.dx*.5,y=piece.dy*.5,z=piece.dz*.5;
  const double spin=grain.Next()*Tau,twist=fire?.25:.0;
  Pt ring[3][6];
  const double r[]={fire?.43:.84,1.,fire?.49:.9};
  const double h[]={-1.,fire?-.51:-.71,fire?.22:.47};
  const double bend=.72*(grain.Next()-.5);
  for(int j=0;j<6;++j)
   for(int k=0;k<3;++k)
   {
    const double a=spin+j*Tau/6.+k*twist;
    const double offset=(fire && k==2)?bend:0.;
    ring[k][j]={x*(offset+r[k]*std::cos(a)),y*r[k]*std::sin(a),z*h[k]};
   }
  const Pt tip={x*(fire?-bend:.173),y*.097,z},foot={0.,0.,-z};
  for(int j=0;j<6;++j)
  {
   const int next=(j+1)%6;
   const Tint blue=Tint{108,203,220,122}.Shade(.62+.37*grain.Next());
   Tri(foot,ring[0][next],ring[0][j],fire?Tint{255,177,44,255}:blue.Shade(.56));
   for(int i=0;i<2;++i)
   {
    const Tint tone=fire?(i?Tint{255,153,42,255}:Tint{255,224,125,255}):blue.Shade(i?1.:.65);
    Quad(ring[i][j],ring[i][next],ring[i+1][next],ring[i+1][j],tone);
   }
   Tri(tip,ring[2][j],ring[2][next],fire?Tint{255,83,18,255}:blue.Shade(1.28));
  }
 }
 void Box(double x,double y,double z, double dx,double dy,double dz,Tint mat)
 {
  const Pt a{x-dx*.5,y-dy*.5,z-dz*.5},u{dx,0.,0.},v{0.,dy,0.},w{0.,0.,dz};
  const Pt b=a+u+v+w;
  Quad(a,a+v,a+u+v,a+u,mat.Shade(.7));
  Quad(a+w,a+w+u,b,a+w+v,mat);
  Quad(a,a+u,a+u+w,a+w,mat);
  Quad(a+u,a+u+v,b,a+u+w,mat);
  Quad(b,b-u,a+v,a+v+u,mat);
  Quad(a+v,a,a+w,b-u,mat);
 }
 // Individually cut, chamfered treads. The collision plane below them stays
 // continuous so the camera never bobs between individual risers.
 void Tread()
 {
  const int n=static_cast<int>(std::ceil(piece.dx/88.));
  const double w=piece.dx/n;
  for(int i=0;i<n;++i)
  {
   const double x=(i-(n-1)*.5)*w,l=x-w*.5+.27,r=x+w*.5-.27;
   const double back=piece.dy*.5,front=-back,top=piece.dz*.5;
   const double wear=1.0+1.05*grain.Next();
   const Pt a{l,front,top-wear},b{r,front,top-wear};
   const Pt c{r,front+wear,top},d{l,front+wear,top};
   const Tint stone=Slate.Shade(.88+.24*grain.Next());
   Quad(d,c,{r,back,top},{l,back,top},stone);
   Quad(a,b,c,d,stone.Shade(1.21));
   Quad({l,front,-top},{r,front,-top},b,a,stone.Shade(.72));
   Quad({r,back,-top},{l,back,-top},{l,back,top},{r,back,top},stone.Shade(.62));
   Quad({l,back,-top},{l,front,-top},a,{l,back,top},stone.Shade(.65));
   Tri({l,back,top},a,d,stone.Shade(.63));
   Quad({r,front,-top},{r,back,-top},{r,back,top},b,stone.Shade(.64));
   Tri(b,{r,back,top},c,stone.Shade(.65));
   Box(x,0.,-.5*top,w,piece.dy-2*wear,top,stone.Shade(.42));
  }
 }
 // Alternating closed links instead of solid rods hanging off the wall.
 void Link()
 {
  const double rx=piece.dx*.5,ry=piece.dy*.5;
  Pt p[12][5];
  for(int i=0;i<12;++i)
  {
   const double a=Tau*i/12.;
   for(int j=0;j<5;++j)
   {
    const double t=Tau*j/5.,k=(std::max(rx,ry)-1.11)+std::cos(t)*1.11;
    const double u=k*std::cos(a),v=std::sin(t)*1.11;
    p[i][j]={rx>ry?u:v,rx>ry?v:-u,(6.76+std::cos(t)*1.11)*std::sin(a)};
   }
  }
  for(int i=0;i<12;++i) for(int j=0;j<5;++j)
   Quad(p[i][j],p[i][(j+1)%5],p[(i+1)%12][(j+1)%5],p[(i+1)%12][j],Iron);
 }
 // A sprung ring of individually laid wedge stones below the stair soffit.
 void Vault()
 {
  const double bottom=-piece.dz*.5;
  for(int i=0;i<15;++i)
  {
   const auto point=[&](int n,int high,double side)
   {
    const double t=Tau*(i+n+(n?-.012:.012))/30.;
    const bool key=i==7;
    return Pt{(high?207.:170.)*std::cos(t),side*(key?22.:19.),
      bottom+(high?109.:(key?54.:63.))*std::sin(t)};
   };
   const Tint block=Lime.Shade(i==7?1.07:.72+.19*grain.Next());
   for(double side:{-1.,1.})
   {
    const int a=side>0.?1:0;
    Quad(point(a,0,side),point(a,1,side),point(1-a,1,side),point(1-a,0,side),block);
   }
   for(int k=0;k<2;++k)
   {
    Quad(point(k,k,1.),point(k,k,-1.),point(1-k,k,-1.),point(1-k,k,1.),block.Shade(.76));
    Quad(point(k,1-k,1.),point(k,1-k,-1.),point(k,k,-1.),point(k,k,1.),block.Shade(.51));
   }
  }
 }
 void Cask()
 {
  const double z[]={-58.,-43.,-31.,0.,31.,43.,58.};
  const double radius[]={40.,44.,46.,47.5,46.,44.,40.};
  for(int j=0;j<16;++j)
  {
   const double t=j*Tau/16.;
   const auto at=[&](int i,int k)
   {
    const double a=t+k*Tau/16.;
    return Pt{radius[i]*std::cos(a),radius[i]*std::sin(a),z[i]};
   };
   const Tint tone=Oak.Shade(.74+.43*grain.Next());
   for(int i=0;i<6;++i)
    Quad(at(i,0),at(i,1),at(i+1,1),at(i+1,0),i==1||i==4?Iron:tone);
   Tri({0.,0.,58.},at(6,0),at(6,1),Oak.Shade(.88));
   Tri({0.,0.,-58.},at(0,1),at(0,0),tone);
  }
 }
 void Build()
 {
  const auto& p=piece;
  switch(p.kind)
  {
   case F::Rock: case F::Boulder:Ledge();return;
   case F::Crystal: case F::Flame:Prism();return;
   case F::Tread:Tread();return;
   case F::Vault:Vault();return;
   case F::Wood:
    if(p.dx==95. && p.dy==95. && p.dz==116.){if(p.yaw==0.)Cask();return;}
    break;
   case F::Bars:
    if(p.dx==101. && p.dy==101. && p.dz==13.)return;
    if(p.dz==16. && p.dx+p.dy==14.){Link();return;}
    break;
   default:break;
  }
  Tint tint=Slate;
  switch(p.kind)
  {
   case F::Paving:tint=p.y<-4600.?Tint{92,85,77,8}:Tint{132,125,116,8};break;
   case F::Stone:tint=p.y<-5200.?Tint{89,85,80,8}:Ashlar;break;
   case F::Trim:tint=(p.dx==73. && p.dy==47.)?Straw:Lime;break;
   case F::Wood:case F::Plank:tint=p.dz==14. && p.dx==91.?Straw:Oak;break;
   case F::Iron:case F::Bars:tint=grain.Next()<.23?Rust:Iron;break;
   default:return;
  }
  Box(0.,0.,0.,p.dx,p.dy,p.dz,tint.Shade(.9+.14*grain.Next()));
 }
};

template<class Sink>
inline void Build(const Part& piece,Sink& sink)
{
 Surface<Sink>(piece,sink).Build();
}
}
