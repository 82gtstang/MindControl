#include "GamepadControls.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

using namespace HeroPad;

static void triggers()
{
 Trigger t;
 assert(!t.update(false,.41f));
 assert(t.update(false,.42f)==1);
 assert(!t.update(false,1.f) && !t.update(false,.22f));
 assert(t.update(false,.21f)==-1 && !t.update(false,0.f));
 // Button-first and axis-first drivers should both give one press and release.
 assert(t.update(true,0.f)==1 && !t.update(true,.9f));
 assert(!t.update(false,.30f) && t.update(false,0.f)==-1);
 assert(t.update(false,.7f)==1 && !t.update(true,.6f));
 assert(!t.update(true,0.f) && t.update(false,0.f)==-1);
 assert(t.update(true,0.f)==1 && t.update(false,0.f)==-1);

 // Disconnecting mid-draw must never shoot or re-arm before a real release.
 assert(t.update(false,1.f)==1);
 t.cancel();
 assert(!t.update(false,.30f) && !t.update(false,.80f));
 assert(!t.update(true,0.f) && !t.update(false,0.f));
 assert(t.update(false,.65f)==1 && t.update(false,0.f)==-1);
}

static void bow()
{
 // LT stays down between shots. Holding RT through cooldown never repeats.
 Trigger right;
 for(int shot=0;shot<2;++shot)
 {
  assert(bowAction(right.update(true,.6f),Aim,true,0.f)==BowAction::Shoot);
  assert(bowAction(right.update(true,1.f),Aim,true,.5f)==BowAction::Ignore);
  assert(bowAction(right.update(true,.9f),Aim,true,0.f)==BowAction::Ignore);
  assert(bowAction(right.update(false,0.f),Aim,true,0.f)==BowAction::Ignore);
 }
 assert(bowAction(1,Aim,true,.01f)==BowAction::Ignore);
 assert(bowAction(1,Aim,false,0.f)==BowAction::Ignore);
 assert(bowAction(1,-1,true,0.f)==BowAction::Ignore);
 assert(bowAction(1,-1,false,0.f)==BowAction::Draw);
 assert(bowAction(-1,Attack,false,0.f)==BowAction::Release);
 assert(bowAction(-1,0,false,0.f)==BowAction::Ignore);
 assert(bowAction(-1,-1,false,0.f)==BowAction::Ignore);
}

static void cursor()
{
 Cursor c;
 assert(!c.move(.16,0.,.04,2.,1.) && !c.move(.1,-.1,.04,2.,1.));
 assert(!c.move(1.,0.,.04,0.,1.));
 assert(!c.move(std::numeric_limits<double>::infinity(),0.,.04,2.,1.));
 assert(c.x==.5 && c.y==.5);
 assert(c.move(1.,0.,.04,2.,1.) && std::abs(c.x-.52)<1e-8);
 assert(c.move(0.,1.,1.,2.,1.) && std::abs(c.y-.44)<1e-8);
 const double x=c.x,y=c.y;
 assert(c.move(-1.,-1.,.02,2.,1.));
 assert(c.x<x && c.y>y && std::abs(std::hypot((c.x-x)*2.,c.y-y)-.02)<1e-8);
 c.nudge(4.,-2.,2.);
 assert(c.x==1. && c.y==0.);
 c.nudge(-4.,2.,2.);
 assert(c.x==0. && c.y==1.);
 for(float w:{720.f,1280.f,1600.f,1920.f})
 {
  const float h=720.f;
  const CoopUI::Layout ui(w,h);
  for(bool coop:{false,true})
  {
   FCoopMenu menu;
   c.center(coop?ui.right():ui.left(),w,h);
   assert(menu.Press(c.x*w,c.y*h,w,h,false,false,false,1.,0,false,{0,true,true})==CoopUI::Action::Consume);
   assert(menu.Screen==(coop?CoopUI::Page::Mode:CoopUI::Page::Playing));
   for(int i=0;i<HeroClasses::Count;++i)
   {
    c.center(ui.heroClass(i),w,h);
    assert(ui.heroClass(i).hit(c.x*w,c.y*h));
   }
  }
 }
}

static void maps()
{
 using TravelMap::Page;
 TravelMap::Gesture gesture;
 for(bool below:{false,true})for(bool local:{false,true})
 {
  HeroPad::map(gesture,below,local);
  assert(gesture.page==(below?Page::Dungeon:local?Page::Town:Page::Realm));
  assert(gesture.pinned(0.) && !gesture.release(0,.1));
  HeroPad::map(gesture,below,local);
  assert(gesture.page==Page::Closed && !gesture.pinned(1.));
 }
 assert(gesture.press(3,Page::Town,false,2.));
 HeroPad::map(gesture,false,true);
 assert(gesture.page==Page::Closed && !gesture.release(3,2.1));
 assert(gesture.press(4,Page::Realm,false,3.) && gesture.release(4,3.1));
 assert(gesture.page==Page::Closed);
}

static void spells()
{
 using namespace Spellcraft;
 SpellShortcuts::Bar bar;
 assert(nextSpell(bar,Ember,10)==-1);
 assert(bar.bind(4,Tempest,10) && nextSpell(bar,Mend,1)==-1);
 assert(bar.bind(0,Mend,10) && bar.bind(8,Ember,10));
 assert(nextSpell(bar,-1,10)==Mend && nextSpell(bar,Mend,10)==Tempest);
 assert(nextSpell(bar,Mend,1)==Ember && nextSpell(bar,Ember,1)==Mend);
 bar.clear(0);
 assert(nextSpell(bar,Ember,1)==Ember);

 SpellShortcuts::Gesture drag;
 drag.begin(Pointer,SpellShortcuts::Row,Mend,0,0,5);
 assert(!drag.move(0,20,0) && !drag.move(Attack,20,0) && !drag.active());
 assert(drag.move(Pointer,20,0) && drag.active());
}

static void cannon(int side)
{
 using GunnerLoad::Step;
 GunnerLoad::Controls guns;
 const int owner=side<0?Port:Starboard;
 const int other=side<0?Starboard:Port;
 const auto press=[&](){return guns.press(side,owner,0.,0.,1.,0.f);};
 assert(press()==side);
 guns.toggle();
 assert(!guns.press(side,0,0.,0.,1.,0.f));
 releaseBank(guns,side);
 guns.cancel(owner);
 assert(guns.step(side)==Step::Load && guns.release(0,0.,0.));
 assert(guns.step(side)==Step::Ram);
 guns.reset();
 assert(!press());
 releaseBank(guns,-side);
 guns.cancel(other);
 assert(guns.step(side)==Step::Load);
 releaseBank(guns,side);
 assert(guns.step(side)==Step::Ram && !press());
 releaseBank(guns,side);
 assert(guns.step(side)==Step::Fuse && !press() && !guns.tick(.2f,0,0));
 releaseBank(guns,side);
 assert(!guns.tick(.5f,0,0) && guns.step(side)==Step::Fuse);
 assert(!press() && !guns.tick(.3f,0,0));
 guns.cancel(owner);
 assert(!guns.tick(.4f,0,0) && !press());
 assert(!guns.tick(.3f,0,0) && guns.tick(.3f,0,0)==side);
 releaseBank(guns,side);
 assert(guns.step(side)==Step::Load && guns.step(-side)==Step::Load && !guns.tick(.5f,0,0));
}

int main()
{
 constexpr int owners[]={Pointer,Aim,Attack,Port,Starboard};
 for(int i=0;i<5;++i)
 {
  assert(owners[i]>TravelMap::Mouse);
  for(int j=0;j<i;++j)assert(owners[i]!=owners[j]);
 }
 triggers();
 bow();
 cursor();
 maps();
 spells();
 for(int side:{-1,1})cannon(side);
 std::cout<<"Gamepad triggers, bow, menu cursor, maps, quick spells, cannon banks and input ownership passed.\n";
}
