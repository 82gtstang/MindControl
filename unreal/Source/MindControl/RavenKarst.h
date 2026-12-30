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
// Finer cells close to the prison keep the dense ironwork below 16-bit
// section limits. All cells use the same 12 metre UV repeat.
inline constexpr int Cells=25;
inline int Cell(double y)
{
 const double d=std::max(0.,-y);
 return d<5400.?int(d/900.)+int(d>=2180.):6+int(d/3600.);
}
inline double AnchorY(int i)
{
 return i<7?-1200.*std::round((i+.5-int(i>=3))*.75):-(i-6)*3600.-2400.;
}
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
constexpr Tint Bronze{181,134,68,188},Hemp{166,128,74,86},Damask{113,27,31,72};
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
 // Tapered hand-forged rod between two points, with closed ends. A low
 // section count keeps an octagonal hammer finish on the ironwork.
 void Rod(Pt a,Pt b,double r,double t,Tint metal,int n=6,bool closeEnds=true)
 {
  Pt w=b-a;
  w=w*(1./std::sqrt(w.Dot(w)));
  Pt u=w.Cross(std::abs(w.z)>.91?Pt{1.,0.,0.}:Pt{0.,0.,1.});
  u=u*(1./std::sqrt(u.Dot(u)));
  const Pt v=w.Cross(u);
  const auto d=[&](int i){return u*std::cos(i*Tau/n)+v*std::sin(i*Tau/n);};
  for(int i=0;i<n;++i)
  {
   const Pt l=d(i),h=d(i+1);
   Quad(a+l*r,a+h*r,b+h*t,b+l*t,metal);
   if(closeEnds){Tri(a,a+h*r,a+l*r,metal);Tri(b,b+l*t,b+h*t,metal.Shade(1.14));}
  }
 }
 // A wrought basket on the torch bracket, with a flared lip, hooked bars
 // and an ash-blackened central socket.
 void Basket()
 {
  Rod({0.,0.,-30.},{0.,0.,-14.},4.3,10.,Iron,10);
  Rod({0.,0.,-20.},{0.,0.,-17.},9.,9.,Bronze,10);
  Rod({0.,0.,-14.},{0.,0.,-8.},9.,14.,Rust,12);
  for(int j=0;j<10;++j)
  {
   const auto p=[](int i,double r,double z){return Pt{r*std::cos(i*Tau/10.),r*std::sin(i*Tau/10.),z};};
   Rod(p(j,10.,-13.),p(j,17.,6.),1.54,1.05,Iron,5);
   Rod(p(j,17.,6.),p(j,19.,10.),1.55,.09,Bronze,5);
   Rod(p(j,15.,1.),p(j+1,15.,1.),1.47,1.47,Rust,5);
  }
 }
 void Rail()
 {
  const double slope=piece.dz-65.,sign=piece.x<0.?-1.:1.;
  for(double s:{-1.,1.})
  {
   if(s>0. && piece.y<-3000.)continue; // The previous run already has this post.
   const double z=s*slope*.5;
   Rod({sign*22.,s*142.,z-10.},{0.,s*142.,z},2.5,3.1,Iron);
   Rod({0.,s*142.,z-7.},{0.,s*142.,z+7.},5.,5.,Bronze);
   Rod({0.,s*142.,z+7.},{0.,s*142.,z+16.},5.,.3,Iron);
  }
  // A shallow catenary, with alternating turns of twisted hemp.
  for(int j=0;j<28;++j)
  {
   const auto point=[&](int i)
   {
    const double t=i/28.;
    return Pt{0.,284.*(t-.5),slope*(t-.5)-15.*std::sin(.5*Tau*t)};
   };
   Rod(point(j),point(j+1),3.,3.,j%2?Hemp:Hemp.Shade(.79),5,false);
  }
 }
 void Forging()
 {
  Box(0.,2.,0.,13.,6.,216.,Iron);
  for(int row=0;row<3;++row)
  {
   const double z=-70.+70.*row;
   Box(0.,1.,z,103.,7.,10.,Iron);
   for(double s:{-1.,1.})
   {
    Rod({s*43.,4.,z},{s*43.,9.,z},3.8,2.3,Bronze,8);
    for(double end:{-1.,1.})
    {
     const auto point=[&](int i)
     {
      const double t=i/10.,a=t*Tau*.941,r=18.-t*14.;
      return Pt{s*(22.+r*std::sin(a)),4.,z+end*(18.-r*std::cos(a))};
     };
     for(int j=0;j<10;++j)
      Rod(point(j),point(j+1),2.28-.119*j,2.161-.119*j,Iron.Shade(1.5),4,j==9);
    }
   }
   Rod({0.,4.,z},{0.,11.,z},7.,4.,Bronze,8);
  }
 }
 void Pennon()
 {
  Rod({-55.,0.,109.},{55.,0.,109.},3.,3.,Bronze,8);
  const int n=24;
  const auto point=[](int j,double f)
  {
   const double x=j/24.-.5;
   return Pt{x*95.,3.+4.*std::cos(7.*Tau*x)+f*2.,108.-f*(212.-66.*std::abs(x))};
  };
  for(int j=0;j<n;++j)
  {
   for(int k=0;k<5;++k)
   {
    const double a=k/5.,b=(k+1)/5.;
    Quad(point(j,b),point(j,a),point(j+1,a),point(j+1,b),j==0||j==23?Hemp:Damask.Shade(1.-k*.073));
   }
   const auto hem=Hemp.Shade(.94);
   const Pt raised{0.,.35,0.};
   Quad(point(j,.962)+raised,point(j,.94)+raised,point(j+1,.94)+raised,point(j+1,.962)+raised,hem);
  }
  // Paired feathered wings over a drop-shaped escutcheon.
  for(double s:{-1.,1.})
  {
   for(int k=0;k<5;++k)
   {
    const double x=s*(37.-5.*k),z=52.-k*9.;
    Tri({0.,12.,21.-k*6.},{x,12.,z},{x*.7,12.,z-17.},Hemp);
   }
   Tri({0.,12.,29.},{s*12.,12.,21.},{0.,12.,-39.},Hemp);
   Rod({s*44.,0.,108.},{s*44.,0.,96.},3.3,3.3,Iron);
  }
  Tri({0.,12.,25.},{0.,12.,43.},{15.,12.,35.},Hemp);
 }
 void Badge(double z)
 {
  // Dressed ovolo mouldings along the curve of each arch and a carved
  // compass rose held by a hammered brass pin in the central keystone.
  for(int j=0;j<16;++j)
  {
   const auto edge=[&](int i,double lift)
   {
    const double t=Tau*i/32.;
    return Pt{(178.+lift*.39)*std::cos(t),20.,z+4.+(68.+lift)*std::sin(t)};
   };
   Rod(edge(j,0.),edge(j+1,0.),3.2,3.2,Lime,5);
   Rod(edge(j,23.),edge(j+1,23.),2.1,2.1,Slate,5);
   if(j==7 || j==8)continue;
   const double a=Tau*(j+.5)/32.;
   const Pt c{183.*std::cos(a),19.,z+83.*std::sin(a)};
   Rod(c,c+Pt{0.,3.,0.},4.,2.6,Bronze,6);
  }
  const double h=z+80.;
  Rod({0.,19.,h},{0.,25.,h},24.,21.,Iron,12);
  Rod({0.,25.,h},{0.,27.,h},20.,19.,Bronze,12);
  Rod({0.,27.,h},{0.,28.,h},17.,16.,Iron,12);
  for(int j=0;j<8;++j)
  {
   const auto q=[&](double u,double r,double v)
   {
    const double a=Tau*(j+u)/8.;
    return Pt{r*std::cos(a),v,h+r*std::sin(a)};
   };
   Tri(q(0.,2.,29.),q(.5,5.,28.4),q(0.,15.9,28.5),Bronze);
   Tri(q(0.,2.,29.),q(0.,15.9,28.5),q(-.5,5.,28.4),Bronze.Shade(1.28));
  }
  Rod({0.,28.,h},{0.,30.,h},4.,2.4,Bronze,7);
 }
 void Vault()
 {
  const double bottom=-piece.dz*.5;
  Badge(bottom);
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
   if(j%2==0)
    for(double h:{-37.,37.})
     Rod({43.*std::cos(t),43.*std::sin(t),h},{47.*std::cos(t),47.*std::sin(t),h},
         1.87,1.23,Rust.Shade(1.42),5);
  }
 }
 void Boards()
 {
  const bool floorboard=piece.dy==96.;
  const double w=piece.dx,depth=piece.dy,thickness=piece.dz;
  const double plank=(floorboard?depth:w)*.25;
  for(int i=0;i<4;++i)
  {
   const double c=plank*(i-1.5);
   const Tint wood=Oak.Shade(.72+.52*grain.Next());
   if(floorboard)Box(0.,c,-1.,w,plank-.47,thickness-2.,wood);
   else Box(c,0.,-.08,plank-.42,depth,thickness-.16,wood);
   for(double side:{-1.,1.})
   {
    const double x=floorboard?side*171.:c,y=floorboard?c:side*(depth*.5-16.);
    Rod({x,y,thickness*.5-2.5},{x,y,thickness*.5-(floorboard?.52:.008)},1.81,1.31,Iron,5);
   }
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
   case F::Pennon:Pennon();return;
   case F::Basket:Basket();return;
   case F::Hawser:Rail();return;
   case F::Strap:Forging();return;
   case F::Vault:Vault();return;
   case F::Wood:
    if(p.dx==95. && p.dy==95. && p.dz==116.){if(p.yaw==0.)Cask();return;}
    if(p.dx==117. && p.dy==249.){Boards();return;}
    break;
   case F::Plank:
    if(p.dy==96. && p.dz==14.){Boards();return;}
    break;
   case F::Bars:
    if(p.dx==25. && p.dy==25. && p.dz==12.)return;
    if(p.dx==101. && p.dy==101. && p.dz==13.)return;
    if(p.dz==16. && p.dx+p.dy==14.){Link();return;}
    if(p.dx==63. && p.dy==71. && p.dz==39.)
    {
     Box(0.,0.,0.,59.,67.,38.,Iron);
     for(double s:{-1.,1.})
     {
      Box(0.,0.,s*16.,61.,69.,5.,Rust);
      for(double t:{-1.,1.})
      {
       Rod({s*29.,t*16.,0.},{s*31.4,t*16.,0.},4.,2.84,Bronze.Shade(.75));
       Rod({t*15.,s*33.,0.},{t*15.,s*35.4,0.},4.,2.84,Bronze.Shade(.74));
      }
     }
     return;
    }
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
