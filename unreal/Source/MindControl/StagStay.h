#pragma once
#include <algorithm>
#include <cmath>

// A key is valid for one completed rest. Only the key is serialized, never
// the open register, the camera cut, or the sleeping mesh transform.
namespace StagStay
{
 inline constexpr int Rooms=5, Desk=Rooms, Away=-1, Price=5;
 inline constexpr float LieDown=.36f, Rise=4.5f, End=Rise+.50f;
 inline constexpr bool valid(int i){return i>=0 && i<Rooms;}
 inline constexpr double roomX(int i){return -729.+302.*i;}
 inline constexpr double bedX(int i){return roomX(i)+(i%2?-18.:18.);}

 // Coordinates in the imported inn's frame, measured at the player's feet.
 // The inn has a second floor directly above reception.
 inline int target(double x,double y,double feet)
 {
  if(std::abs(feet-16.)<18. && y>=195. && y<=367. && std::abs(x+340.)<=165.) return Desk;
  if(std::abs(feet-341.)>17. || y<180. || y>543.) return Away;
  for(int i=0;i<Rooms;++i)
   if(std::abs(x-roomX(i))<140. && std::abs(x-bedX(i))<=150.) return i;
  return Away;
 }

 enum class Mode { Explore, Register, Rest };
 struct Stay
 {
  int key=Away, selected=Rooms-1;
  Mode mode=Mode::Explore;
  float elapsed=0.f;
  bool busy() const {return mode!=Mode::Explore;}
  bool desk() const {return mode==Mode::Register;}
  bool sleeping() const {return mode==Mode::Rest;}
  bool inBed() const {return sleeping() && elapsed>=LieDown && elapsed<Rise;}
  bool booked() const {return valid(key);}
  void load(int saved){*this=Stay{}; key=valid(saved)?saved:Away;}
  bool open(int where)
  {
   if(where!=Desk || booked() || busy()) return false;
   mode=Mode::Register;
   return true;
  }
  void cancel(){mode=Mode::Explore; elapsed=0.f;}
  bool rent(int where,int& purse)
  {
   if(!desk() || booked() || !valid(selected) || where!=Desk || purse<Price) return false;
   key=selected;
   purse-=Price;
   cancel();
   return true;
  }
  bool sleep(int where)
  {
   if(busy() || !booked() || where!=key) return false;
   elapsed=0.f;
   mode=Mode::Rest;
   return true;
  }
  float shade() const
  {
   if(!sleeping())return 0.f;
   const float a=elapsed<LieDown ? elapsed/LieDown : 1.f-(elapsed-LieDown)/.53f;
   const float b=elapsed<Rise ? 1.f-(Rise-elapsed)/.86f : (End-elapsed)/(End-Rise);
   const float t=std::clamp(std::max(a,b),0.f,1.f);
   return t*t*(3.f-2.f*t);
  }
  bool advance(float dt,float& health,float& stamina)
  {
   if(!sleeping()) return false;
   elapsed+=std::max(0.f,dt);
   if(elapsed<End) return false;
   key=Away;
   health=stamina=100.f;
   cancel();
   return true;
  }
 };

 // Draw and touch use the same centered, height-limited guest register.
 struct Rect
 {
  float x,y,w,h;
  bool hit(float u,float v) const {return u>=x && v>=y && u<x+w && v<y+h;}
 };
 struct Ledger
 {
  float s,x,y;
  explicit Ledger(float w,float h):s(std::min(w*.52f/600.f,h*.84f/530.f)),x(.96f*w-600*s),y(.5f*h-265*s){}
  Rect box(float l,float t,float w,float h) const {return {x+l*s,y+t*s,w*s,h*s};}
  Rect room(int i) const {return box(40.f+106.f*i,200,96,116);}
  Rect leave() const {return box(40,403,167,82);}
  Rect book() const {return box(223,403,337,82);}
 };
}
