#include "GunnerLoad.h"
#include <cassert>
#include <iostream>
#include <limits>
#if __has_include("CoreMinimal.h")
#include "CryptHudLayout.h"
#endif

using namespace GunnerLoad;

static void cycle(int side,int fps)
{
 Controls g;
 assert(!g.manual);
 assert(g.press(side,1,100,100,35,0)==side);
 assert(!g.press(side,1,100,100,35,1));
 assert(!g.press(0,1,100,100,35,0));
 assert(!g.press(2,1,100,100,35,0));
 assert(!g.release(1,100,100));
 g.toggle();
 assert(g.manual && g.step(side)==Step::Load);
 auto tap=[&](int bank)
 {
  assert(!g.press(bank,2,100,100,35,0));
  assert(!g.move(1,100,0));
  assert(!g.release(1,100,100));
  assert(g.release(2,100,100));
 };
 // No visual load while a bank is cooling down, and no accidental
 // loading if the player slides off the first tap.
 assert(!g.press(side,2,100,100,35,1) && !g.release(2,100,100));
 assert(!g.press(side,2,100,100,35,0) && g.release(2,160,100));
 assert(g.step(side)==Step::Load && g.progress(side)==0.f);
 tap(side);
 assert(g.step(side)==Step::Ram && g.progress(side)>.32f);
 tap(-side);
 assert(g.step(-side)==Step::Ram);
 assert(!g.press(side,2,100,100,35,0));
 assert(g.release(2,100,160)); // down does not ram
 assert(g.step(side)==Step::Ram);
 assert(!g.press(side,2,100,100,35,0));
 assert(g.move(2,100,88));
 assert(g.progress(side)>.4f && g.progress(side)<.6f);
 assert(g.release(2,100,88));
 assert(g.step(side)==Step::Ram);
 assert(!g.press(side,2,100,100,35,0));
 assert(g.release(2,100,62)); // flick: no move event between press and release
 assert(g.step(side)==Step::Fuse && g.step(-side)==Step::Ram);
 assert(!g.press(-side,1,100,100,35,0));
 assert(g.move(1,100+side*37,100));
 assert(g.release(1,100,100)); // horizontal swipe counts even after returning
 assert(g.step(-side)==Step::Fuse);
 assert(!g.press(side,2,100,100,35,0));
 assert(!g.press(-side,1,100,100,35,0) && !g.release(1,100,100));
 assert(!g.tick(.22f,0,0) && g.progress(side)>.75f);
 assert(g.release(2,100,100) && !g.tick(.55f,0,0));
 assert(g.step(side)==Step::Fuse);
 assert(!g.press(side,2,100,100,35,0));
 assert(g.move(2,180,100) && !g.tick(.6f,0,0));
 assert(!g.press(side,2,100,100,35,0));
 assert(!g.tick(1.f,0,0)); // background interruption
 assert(!g.press(side,2,100,100,35,0));
 int fired=0;
 for(int i=1;i<=fps*2;++i)
 {
  const int event=g.tick(1.f/fps,0,0);
  if(!event)continue;
  assert(event==side && i>=int(.6*fps) && i<=int(.6*fps)+1);
  ++fired;
 }
 assert(fired==1 && g.step(side)==Step::Load && g.step(-side)==Step::Fuse);
 assert(!g.press(-side,3,100,100,35,0));
 assert(!g.tick(.3f,side>0?1.f:0.f,side<0?1.f:0.f));
 assert(g.step(-side)==Step::Load);
 tap(side);
 g.reset();
 assert(g.manual && g.step(side)==Step::Load && !g.tick(.6f,0,0));
 tap(-side);
 g.toggle();
 assert(!g.manual && g.step(-side)==Step::Load && g.press(side,0,100,100,35,0)==side);
}
#if __has_include("CoreMinimal.h")
static void layout(float width,float height)
{
 const FCryptHudLayout hud(width,height);
 const Switch box(hud.CastSpell.X,hud.CastSpell.Y,hud.Radius);
 assert(box.x>0 && box.y>0 && box.x+box.w<width && box.y+box.h<height);
 assert(box.w>3*hud.Radius && box.h>1.8*hud.Radius);
 const auto clear=[&](FVector2D p,double r)
 {
  return p.X+r<box.x || p.X-r>box.x+box.w || p.Y+r<box.y || p.Y-r>box.y+box.h;
 };
 for(auto p:{hud.CastSpell,hud.Jump,hud.Bag,hud.Skill,hud.Attack,hud.Interact})assert(clear(p,hud.Radius));
 for(auto p:{hud.LeftThumbCenter,hud.RightThumbCenter})assert(clear(p,hud.StickRadius));
 for(int i=0;i<9;++i)assert(clear(hud.QuickSlot(i),hud.QuickSlotSize()*.5));
 assert(box.y>hud.MapOrigin.Y+hud.MapSize.Y);
}
#endif
int main()
{
 const Switch box(700.,400.,40.);
 assert(box.hit(box.x,box.y) && box.hit(box.x+.5*box.w,box.y+.5*box.h));
 assert(!box.hit(box.x+box.w,box.y) && !box.hit(box.x,box.y+box.h));
 for(int side:{-1,1})
  for(int fps:{15,24,30,45,60,90,120})cycle(side,fps);
#if __has_include("CoreMinimal.h")
 for(int h:{360,480,540,720,900,1080,1440,1812})
  for(int ratio=100;ratio<=250;++ratio)layout(h*ratio/100.f,h);
 std::cout<<"Gunner toggle passed 1208 phone and foldable layouts.\n";
#endif
 std::cout<<"Both cannon banks passed quick fire, tap, ram, fuse, cooldown and cancellation checks.\n";
}
