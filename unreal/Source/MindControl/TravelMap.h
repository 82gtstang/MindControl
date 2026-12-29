#pragma once

namespace TravelMap
{
enum class Page { Closed, Town, Realm, Dungeon };
inline constexpr int Mouse=100;
inline constexpr double PinSeconds=4.;
inline bool InRaven(double x,double y)
{
 return x>=-42500. && x<=-4000. && y>=-14600. && y<=12800.;
}

// Track the finger that began the gesture, independently of the two sticks.
// Time can cross the threshold between the last rendered frame and release.
struct Gesture
{
 Page page=Page::Closed;
 int owner=-1;
 double started=0.;
 bool pinned(double now) const
 {
  return page!=Page::Closed && (owner<0 || now-started>PinSeconds);
 }
 void reset(){*this=Gesture{};}
 bool press(int finger,Page target,bool onSheet,double now)
 {
  if(page!=Page::Closed)
  {
   if(!onSheet && target==Page::Closed) return false;
   if(owner<0) reset();
   return true;
  }
  if(target==Page::Closed) return false;
  page=target;
  owner=finger;
  started=now;
  return true;
 }
 bool release(int finger,double now)
 {
  if(finger<0 || owner!=finger) return false;
  if(pinned(now)) owner=-1;
  else reset();
  return true;
 }
};
}
