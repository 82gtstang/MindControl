#pragma once
#include <cmath>
#include <initializer_list>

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
constexpr V Oak{.19,.077,.026}, Pitch{.037,.022,.016}, Gilt{.76,.40,.087};
constexpr V Linen{.86,.77,.58}, Amber{1.,.54,.13};
constexpr V Pennants[]={{.036,.115,.29},{.082,.27,.16},{.40,.022,.026},{.045,.052,.068},
                        {.022,.22,.23},{.29,.058,.17},{.52,.145,.04},{.034,.18,.37},{.19,.061,.30}};
enum Finish { Timber, Cloth, Hardware, Lantern };
struct Beam { double aft,fore,halfWidth; };
constexpr Beam Footing[]={{-870.,-575.,186.},{-575.,490.,237.},{490.,730.,168.},{730.,853.,79.}};

// One indexed surface per ship. A repeated fourth corner denotes a triangle.
template<class Emit>
void Build(int number,Emit face)
{
 const bool patrol=number==2 || number==3;
 const bool threeMasts=patrol || number==0 || number==5;
 const V dye=Pennants[number];
 const V canvas=patrol?Linen*.70:Linen;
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
   if(sides>=6)
   {
    face(a,a+q,a+p,a+p,paint,finish);
    face(b,b+p*taper,b+q*taper,b+q*taper,paint,finish);
   }
  }
 };

 // Loft the keel, bilge and wale through changing sections. Close both
 // ends and the underside so that swimmers can see a complete hull.
 struct Frame { double x,width,depth,sheer; };
 constexpr Frame stations[]={{-897,184,68,55},{-765,222,121,29},{-575,250,162,10},
  {-310,269,191,2},{0,273,201,0},{283,265,185,3},{490,244,157,6},
  {688,193,117,11},{807,133,83,24},{886,68,56,47},{941,7,34,80}};
 constexpr int count=sizeof(stations)/sizeof(Frame);
 const auto hull=[](Frame f,int tier,double sign)
 {
  const double widths[]={.056,.54,.86,.984,1.015,1.,1.01,1.01};
  const double levels[]={-f.depth,-.81*f.depth,-.43*f.depth,0.,44.+f.sheer*.4,
                          94.+f.sheer*.25,106.+f.sheer*.25,Deck};
  return V{f.x,sign*f.width*widths[tier],levels[tier]};
 };
 const auto rail=[&](double x,double side)
 {
  int i=1;
  while(i<count-1 && stations[i].x<x) ++i;
  const Frame a=stations[i-1],b=stations[i];
  const double t=(x-a.x)/(b.x-a.x);
  return hull(a,7,side)*(1.-t)+hull(b,7,side)*t+Up*(79.+a.sheer*(1.-t)+b.sheer*t);
 };
 const V strakes[]={Pitch,Oak*.46,Oak*.7,Oak,Oak*1.25,Gilt,dye};
 for(int i=0;i<count;++i)
 {
  const Frame a=stations[i];
  const V port=hull(a,7,-1.),star=hull(a,7,1.);
  const V lift=Up*(79.+a.sheer);
  for(double side:{-1.,1.})
  {
   const V base=hull(a,7,side);
   rod(base,base+lift,8.,Oak);
   if(i==0) rod(base+lift,base+lift+Up*15.,10.,Gilt,6);
  }
  if(i==0 || i==count-1)
  {
   const double sign=i?1.:-1.;
   for(int j=0;j<7;++j)
    face(hull(a,j,-sign),hull(a,j,sign),hull(a,j+1,sign),hull(a,j+1,-sign),strakes[j],Timber);
   rod(port+lift,star+lift,8.,Gilt);
  }
  if(i==count-1) break;
  const Frame b=stations[i+1];
  face(port,hull(b,7,-1.),hull(b,7,1.),star,{.42,.24,.113},Timber);
  face(hull(a,0,1.),hull(b,0,1.),hull(b,0,-1.),hull(a,0,-1.),Pitch,Hardware);
  for(double side:{-1.,1.})
  {
   const Frame l=side>0?a:b,r=side>0?b:a;
   for(int j=0;j<7;++j)
    face(hull(l,j,side),hull(l,j+1,side),hull(r,j+1,side),hull(r,j,side),
         strakes[j],j==5 || j==6?Hardware:Timber);
   const V here=hull(a,7,side),there=hull(b,7,side);
   const V next=Up*(79.+b.sheer);
   rod(here,there,11.,Pitch);
   rod(here+lift,there+next,9.,Gilt);
   rod(here+lift*.56,there+next*.56,5.,Oak);
   if(i<8)
   {
    const V p=(hull(a,4,side)+hull(b,4,side))*.5+Up*24.;
    const V n=(there-here).cross(Up).unit()*(-side);
    rod(p-n*7.,p+n*6.,20.,Gilt,8);
    rod(p+n*6.,p+n*8.,14.,patrol?Pitch:V{.046,.11,.13},8);
    if(!patrol)
    {
     const V glass=p+n*9.;
     rod(glass-Up*13.,glass+Up*13.,1.9,Gilt);
     rod(glass-n.cross(Up)*13.,glass+n.cross(Up)*13.,1.9,Gilt);
    }
   }
  }
 }
 // Stern lamps in brass cages, a grated hatch and a functional-height
 // helm. The camera backs up along the centreline behind the helmsman.
 for(double side:{-1.,1.})
 {
  const V p{-897.,side*184.,289.};
  rod(p,p+Up*42.,18.,Amber,6,1.,Lantern);
  rod(p+Up*42.,p+Up*61.,24.,Gilt,6,.12);
  for(double h:{-15.,15.}) rod(p+Across*h,p+Across*h+Up*42.,3.,Pitch);
 }
 face({131,-78,141},{356,-78,141},{356,78,141},{131,78,141},Pitch,Hardware);
 for(int i=-4;i<=4;++i) rod({131,i*19.,144},{356,i*19.,144},6.,Oak);
 for(double x:{131.,243.,356.}) rod({x,-80,147},{x,80,147},7.,Oak);
 const V wheel{-280,0,241};
 rod({-257,0,Deck},{-257,0,253},15.,Oak,8);
 rod(wheel-Along*12.,wheel+Along*32.,12.,Gilt,8);
 V last=wheel+Across*38.;
 for(int i=1;i<=12;++i)
 {
  const double t=6.283185307179586*i/12.;
  const V radial{0,std::cos(t),std::sin(t)};
  const V p=wheel+radial*38.;
  rod(last,p,4.5,Oak);
  rod(wheel,p+radial*12.,2.9,Gilt);
  last=p;
 }
 const double mainX=threeMasts?-75.:-137.,foreX=threeMasts?495.:434.;
 const double height=number==Merchant?1100.:patrol?1345.:1235.;
 // Billow the panels away from the yards. Taper the upper courses and
 // sew the emblem directly into the cloth without overlay geometry.
 const auto yard=[&](double x,double top,double drop,double width,bool lower)
 {
  rod({x,-width-35.,top},{x,width+35.,top},lower?11.:8.,Oak,8);
  const auto sheet=[&](int col,int row)
  {
   double u=col/6.-1.;
   if(lower && !patrol)
   {
    // The internal seams trace the points of a wind rose.
    const double outer[]={.015,.054,.11,.19,.68,.19,.11,.054,.015};
    const double core[]={.006,.012,.034,.072,.225,.072,.034,.012,.006};
    const int dx=std::abs(col-6);
    const double edge=outer[row];
    const double distance=dx==0?0.:dx==1?core[row]:edge+(1.-edge)*(dx-2)*.25;
    u=col<6?-distance:distance;
   }
   const double v=row/8.,arc=1.-u*u;
   const double fullness=drop*(.065*arc*v+.99*v*(1.-v)*(.65+.35*arc));
   return V{x+fullness,width*u*(1.+.14*v),top-drop*v+arc*(v*49.-8.)};
  };
  for(int i=0;i<12;++i)
  for(int j=0;j<8;++j)
  {
   const int d=std::abs(2*i-11),e=std::abs(2*j-7);
   const bool crest=lower && (patrol?(d<=1 || e<=1):d<=3);
   const bool hem=j==7 || (!lower && (i==0 || i==11));
   const V ink=crest && d==1 && (!patrol || e==1)?Gilt:crest || hem?dye:canvas;
   face(sheet(i,j),sheet(i,j+1),sheet(i+1,j+1),sheet(i+1,j),ink*(i%2?.94:1.),Cloth);
  }
  for(int i:{0,12})
  {
   const double side=i==0?-1.:1.;
   rod({x,side*width,top},{x-22.,0.,top+97.},3.,Pitch);
   const V tie=lower?rail(x-132.,side):V{x+5.,side*(width/.71),top-drop-74.};
   rod(sheet(i,8),tie,3.,Pitch);
  }
 };
 for(double x:{mainX,foreX})
 {
  const bool main=x==mainX;
  const double h=main?height:.84*height,span=main?345.:276.;
  const double lower=h*.646;
  rod({x,0,Deck},{x,0,h},23.,Oak,10,.38);
  rod({x,0,Deck},{x,0,185.},31.,Pitch,8);
  rod({x,0,lower+44.},{x,0,lower+89.},40.,Oak,10,1.57);
  rod({x,0,lower+87.},{x,0,lower+98.},65.,Gilt,10);
  yard(x+19.,lower,lower-398.,span,true);
  yard(x+14.,h-102.,h-lower-176.,span*.71,false);
  for(double side:{-1.,1.})
  {
   const V nest{x,0,lower+58.};
   for(double dx:{-160.,-80.,0.}) rod(rail(x+dx,side),nest,3.2,Pitch);
   for(int k=1;k<12;++k)
   {
    const double f=k/13.;
    rod(rail(x-160.,side)*(1.-f)+nest*f,rail(x,side)*(1.-f)+nest*f,2.,Pitch,3);
   }
  }
  // Swallow-tailed pennant.
  const auto flag=[&](int i,double t)
  {
   return V{x-37.*i,23.*std::sin(i*1.1),h-4.-4.*i-70.*t};
  };
  for(int i=0;i<6;++i) face(flag(i,0.),flag(i,1.),flag(i+1,1.),flag(i+1,0.),dye,Cloth);
  for(double t:{0.,1.}) face(flag(6,t),flag(6,.5),flag(8,t),flag(8,t),Gilt,Cloth);
 }
 rod({mainX,0,height},{foreX,0,height*.84},3.,Pitch);
 const V sprit{1210,0,366};
 rod({715,0,Deck},sprit,16.,Oak,8,.5);
 const V peak{foreX,0,height*.84-5.};
 rod(sprit,peak,4.,Pitch);
 const auto lateen=[&](V a,V b,V c,V color)
 {
  const auto panel=[&](int col,int row)
  {
   const double u=col/8.,v=row/8.,w=1.-u-v;
   return a*u+b*v+c*w+Across*(u*v*w*2070.);
  };
  for(int i=0;i<8;++i)
   for(int j=0;j<8-i;++j)
   {
    const V edge=panel(i,j+1);
    face(panel(i,j),panel(i+1,j),i+j<7?panel(i+1,j+1):edge,edge,color,Cloth);
   }
 };
 const V clew{foreX+190.,0,401.};
 lateen(peak,clew,sprit,canvas);
 rod(clew,{foreX,0,259.},3.,Pitch);
 if(threeMasts)
 {
  const V top{-821,0,883},foot{-821,0,421},tip{-217,0,520};
  rod({top.x,0,Deck},top,17.,Oak,8,.48);
  rod(foot,tip,9.,Oak,6);
  rod(top,{mainX,0,height},3.,Pitch);
  lateen(top,foot,tip,patrol?dye:canvas);
 }
 else rod({-897,0,Deck+134.},{mainX,0,height},3.,Pitch);
}
}
