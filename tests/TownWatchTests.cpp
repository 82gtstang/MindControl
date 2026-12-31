// Build as a standalone C++20 test with unreal/Source/MindControl on the include path.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "TownWatchRules.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace TownWatch;
 static_assert(MaxHP(true)==3*MaxHP(false) && MaxHP(false)>0);
 static_assert(Armor(true)>Armor(false));
 assert(Nearby(sq(HelpRadius),360.));
 assert(!Nearby(sq(HelpRadius+.1),0.));
 assert(!Nearby(sq(2.),-361.));
 for (bool high : {false,true}){
   assert(!InReach(0.,0.,false,high));
   assert(InReach(1.,0.,true,high));
 }
 assert(!InReach(1.,115.,true,false));
 assert(!InReach(sq(173.),0.,true,false));
 assert(InReach(sq(1900.),0.,true,true));
 assert(!InReach(sq(1951.),0.,true,true));
 // One explosion reports several civilians to the same guard in the same frame.
 // It counts as one incident. A later witnessed attack triggers retaliation.
 Response watcher;
 for (int victim=0;victim<5;++victim) {
   const bool fight=watcher.Escalates(2.,false,true);
   assert(!fight);
   watcher.Alert(2.,fight);
   assert(watcher.duty==Duty::Investigate);
 }
 assert(!watcher.Escalates(3.,false,false));
 assert(watcher.Escalates(3.,false,true));
 watcher.Alert(3.,true);
 assert(watcher.duty==Duty::Fight);
 // Hitting a guard in the same explosion initiates combat immediately.
 Response hit;
 hit.Alert(7.,hit.Escalates(7.,false,true));
 hit.Alert(7.,hit.Escalates(7.,true,true));
 hit.Alert(7.,hit.Escalates(7.,false,true));
 assert(hit.duty==Duty::Fight);
 Response old;
 old.Alert(2.,false);
 assert(!old.Escalates(21.,false,true));
 Response g;
 assert(g.duty==Duty::Patrol && !g.Swing(1.,true));
 assert(!g.Escalates(1.,false,true) && g.Escalates(1.,true,false));
 g.Alert(2.,false);
 assert(g.duty==Duty::Investigate && !g.Swing(3.,true));
 assert(!g.Escalates(2.1,false,true) && !g.Escalates(2.5,false,false));
 assert(g.Escalates(2.5,false,true));
 g.Alert(3.,true);
 g.Alert(3.1,false);
 assert(g.duty==Duty::Fight);
 assert(!g.Swing(3.5,true) && !g.Swing(3.9,true));
 assert(!g.Swing(4.4,false));
 assert(!g.Swing(4.6,true) && !g.Swing(4.9,true));
 assert(g.Swing(5.1,true) && !g.Swing(5.2,true));
 g.Update(5.2,0.,true,true);
 g.Update(9.1,0.,false,true);
 assert(g.duty==Duty::Fight);
 g.Update(9.3,0.,false,true);
 assert(g.duty==Duty::Return && !g.Swing(10.,true));
 g.Alert(20.,true);
 g.Update(21.,sq(Leash+1.),true,true);
 assert(g.duty==Duty::Return);
 g.Alert(23.,true);
 g.Update(24.,0.,true,false);
 assert(g.duty==Duty::Return);
 g.Alert(25.,true);
 g.Update(47.,0.,true,true);
 assert(g.duty==Duty::Return);
 g.Alert(50.,false);
 g.Update(68.,0.,true,true);
 assert(g.duty==Duty::Return);
 std::puts("PASS: TownWatch HP, armor, vertical and horizontal range, visibility, one blast with five civilian reports, mixed guard hit, escalation, interruption, attack timing, search and return.");
}