#include "TravelMapLayout.h"
#include <cassert>
#include <iostream>
using namespace TravelMap;

void timing(Page page)
{
 Gesture g;
 for(int finger:{0,1,9,Mouse})
 {
  assert(g.press(finger,page,false,11.));
  assert(!g.pinned(15.));
  assert(g.release(finger,15.));
  assert(g.page==Page::Closed);
  assert(g.press(finger,page,false,100.));
  assert(!g.release(3,103.8));
  assert(!g.pinned(103.999));
  assert(g.pinned(104.001));
  assert(g.release(finger,104.1));
  assert(g.pinned(3600.));
  assert(!g.press(2,Page::Closed,false,3601.));
  assert(g.page==page);
  assert(g.press(4,Page::Closed,true,3602.));
  assert(!g.release(4,3602.2));
  assert(g.page==Page::Closed);
  assert(g.press(finger,page,false,5.));
  assert(g.release(finger,9.001));
  assert(g.press(2,page,false,10.));
  assert(g.page==Page::Closed);
  assert(g.press(finger,page,false,12.));
  g.reset();
  assert(!g.release(finger,25.) && g.page==Page::Closed);
 }
}

void targets(float w,float h)
{
 const FCryptHudLayout ui(w,h);
 const auto mini=ui.MapOrigin+ui.MapSize*.5;
 const Layout near(ui,0,0,false),town(ui,-20900,0,false),far(ui,0,-95000,false),dungeon(ui,0,0,true);
 assert(near.target(near.tab)==Page::Realm && near.target(mini)==Page::Realm);
 assert(town.target(town.tab)==Page::Realm && town.target(town.compass)==Page::Town);
 assert(town.target(town.hint)==Page::Town && town.atlasScale>0.);
 assert(far.target(mini)==Page::Realm && dungeon.target(mini)==Page::Dungeon);
 assert(far.onSheet(Page::Realm,far.center) && town.onSheet(Page::Town,town.atlasCenter));
 assert(dungeon.onSheet(Page::Dungeon,dungeon.center));
 for(auto p:{ui.Attack,ui.Bag,ui.Jump,ui.Skill,ui.CastSpell,ui.LeftThumbCenter,ui.RightThumbCenter})
  for(const auto* view:{&near,&far,&town,&dungeon}) assert(view->target(p)==Page::Closed);
 assert(!ui.HitBomb(ui.InnTab()));
 assert(ui.BombCenter().X+ui.BombSize().X*.5<ui.InnTab().X-ui.InnTabSize().X*.5);
 for(int i=0;i<=Frontier::Count;++i)
 {
  const auto size=ui.InnRowSize(i),p=ui.InnRow(i);
  for(int dx:{-1,1}) for(int dy:{-1,1})
  {
   const auto at=p+size*FVector2D(dx*.499,dy*.499);
   assert(at.X>=0 && at.X<w && at.Y>=0 && at.Y<h);
   assert(!ui.HitGear(at,ui.SkillBack()) && !ui.Hit(at,ui.Bag));
   for(int j=0;j<=Frontier::Count;++j)
    assert(ui.HitSkillControl(at,ui.InnRow(j),ui.InnRowSize(j))==(j==i));
  }
 }
}
int main()
{
 for(auto page:{Page::Realm,Page::Town,Page::Dungeon}) timing(page);
 for(int height:{360,480,540,720,900,1080,1440,1812})
  for(int ratio=100;ratio<=250;++ratio) targets(height*ratio/100.f,height);
 targets(1200,1080);
 const FCryptHudLayout unfolded(1600,1400);
 assert(Layout(unfolded,0,0,false).onSheet(Page::Realm,unfolded.RightThumbCenter));
 std::cout<<"Map hold/release, multi-touch and nine inn targets passed 1209 layouts.\n";
}
