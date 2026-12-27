#pragma once
#include <cmath>
#include <cstddef>

// World centimetres. X points up the castle avenue, Y towards the abbey.
namespace RavenPlan
{
struct Point { double x,y; };
inline constexpr Point Gate{-39000,0}, Mill{-40500,6900}, Falls{-9300,10400};
inline constexpr Point Market{-24500,0}, Castle{-8500,0}, Inn{-19500,2100}, Pub{-26000,2500};
inline constexpr Point Shops[]={{-15800,-7550},{-21000,-8550},{-25800,-7900}};
inline constexpr Point Store{-28400,-1800}, Guild{-21600,5800}, Temple{-20000,9070};
inline constexpr double RiverWest=-10100.,RiverEast=11200.;
inline constexpr double Bridges[]={-5200.,0.,5000.,8600.};
inline double Canal(double y) {return -32500.+.28*y+.000009*y*y+235.*std::sin(y/1550.);}
inline double Sq(double x) {return x*x;}
inline double Dist2(Point a,Point b) {return Sq(a.x-b.x)+Sq(a.y-b.y);}
inline double Harbor2(Point p) {return Sq((p.x+37200.)/3800.)+Sq((p.y+10400.)/3400.);}
inline bool InChannel(Point p,double width)
{
 return p.y>=RiverWest && p.y<=RiverEast && std::abs(p.x-Canal(p.y))<width;
}
inline Point Stall(int i)
{
 const double angle=(i+.5)*.7853981633974483;
 return {Market.x+1450.*std::cos(angle),1450.*std::sin(angle)};
}
inline Point StallFront(int index)
{
 // The two stalls on the south approach address each other across the street.
 const double a=(index==3?-107.:index==4?107.:(index+.5)*45.+180.)*.017453292519943295;
 return {std::cos(a),std::sin(a)};
}
inline Point Merchant(int index)
{
 const auto p=Stall(index),f=StallFront(index);
 return {p.x-11.*f.x,p.y-11.*f.y};
}
// The quay passes through the western curtain. The eastern water gate spans the canal.
inline constexpr Point WestWall[]={
 {-39000,-850},{-38200,-3260},{-36500,-5340},{-32800,-9340},
 {-28900,-11000},{-24400,-11700},{-19900,-11750},{-15700,-11150},
 {-12100,-9750},{-8800,-7650},{-6200,-5010},{-4500,-1800}};
inline constexpr Point EastWall[]={
 {-39000,850},{-38200,3950},{-36100,7200},{-33100,9340},{-30200,10600},
 {-26600,11400},{-22300,11800},{-18200,11550},{-14100,10400},
 {-10600,8690},{-7400,6110},{-4500,2240}};
inline constexpr int Quay=2, WaterGate=4;
template<std::size_t N> inline double SideAt(const Point (&wall)[N],double x)
{
 for(std::size_t i=1;i<N;++i) if(x<=wall[i].x)
 {
  const Point a=wall[i-1], b=wall[i];
  return a.y+(b.y-a.y)*((x-a.x)/(b.x-a.x));
 }
 return wall[N-1].y;
}

struct Home {Point pos; int yaw, floors;};
// First 25 plots host resident families. Preserve the vault house at index zero.
inline constexpr Home Homes[]={
 {{-33700,6500},0,1},{{-9400,-3870},-10,1},{{-10100,4100},12,2},{{-12400,-6300},197,1},{{-13100,6830},19,2},
 {{-14300,-2520},188,2},{{-16650,-4750},167,1},{{-17500,-2000},166,2},{{-15900,3100},9,1},{{-16350,7200},24,1},
 {{-20500,-2890},171,3},{{-23100,-6400},162,1},{{-22700,-4220},188,2},{{-25500,6150},-14,2},{{-23900,8610},-20,1},
 {{-28700,-8040},198,2},{{-28550,-4160},189,3},{{-28700,1520},-10,2},{{-27000,8350},11,1},{{-28200,4100},14,3},
 {{-35950,-2350},167,2},{{-36000,2320},18,1},{{-35300,4560},7,2},{{-33400,2340},-8,1},{{-32200,7940},6,2},
 {{-7200,-3160},8,1},{{-7800,3510},16,1},{{-11000,-4500},192,2},{{-11900,-2260},185,1},{{-13000,2900},-12,2},
 {{-14200,-5100},167,1},{{-14750,4960},18,1},{{-18450,-8290},172,2},{{-18900,-5300},170,1},{{-18200,4880},18,2},
 {{-17900,9330},22,1},{{-20900,-5660},187,1},{{-22000,-1720},186,2},{{-23450,3420},12,1},{{-24750,-4230},171,1},
 {{-27050,-5610},167,1},{{-30900,-6200},161,2},{{-30800,-2850},192,1},{{-35350,-4280},189,1},{{-33100,4380},-10,2}
};
inline constexpr int Families=25;
}
