#include "TravelMapLayout.h"
#include "MapTrim.h"
#include <cassert>
#include <iostream>
using namespace TravelMap;

void timing(Page page)
{
 for(int finger:{0,1,9,Mouse})
 {
  Gesture g;
  // A brief preview belongs only to the finger that opened it.
  assert(!g.press(finger,Page::Closed,false,10.));
  assert(g.press(finger,page,false,11.));
  assert(!g.release(3,13.));
  g.advance(14.999);
  assert(g.page==page && g.owner==finger && !g.pinned(14.999));
  assert(g.release(finger,14.999));
  assert(g.page==Page::Closed && g.owner==-1);

  // Release may be the first event after the deadline on a slow frame.
  for(double end:{24.,24.001,25.5})
  {
   assert(g.press(finger,page,false,20.));
   g.advance(23.98);
   assert(g.release(finger,end));
   assert(g.owner==-1 && g.pinned(end) && g.page==page);
   assert(!g.press(2,Page::Closed,false,26.));
   assert(g.pinned(3600.) && g.page==page);
   assert(g.press(4,Page::Closed,true,3601.));
   assert(g.page==Page::Closed && !g.pinned(3601.));
   assert(!g.release(4,3601.1));
  }

  // Latch while still held, even if Android never sends the original up.
  assert(g.press(finger,page,false,40.));
  g.advance(44.);
  assert(g.pinned(44.) && g.owner==-1 && g.page==page);
  g.advance(60.);
  assert(g.press(4,Page::Closed,true,61.));
  assert(g.page==Page::Closed);
  // A delayed release cannot close the next finger's map.
  assert(g.press(2,page,false,62.));
  assert(!g.release(finger,62.5));
  assert(g.owner==2 && g.page==page);
  g.advance(66.);
  g.release(2,66.2);
  assert(g.pinned(66.2));
  assert(g.press(2,page,false,67.));
  assert(g.page==Page::Closed);

  // An interruption cancels a short hold but retains a completed pin.
  assert(g.press(finger,page,false,70.));
  g.interrupt(73.999);
  assert(g.page==Page::Closed && !g.release(finger,77.));
  assert(g.press(finger,page,false,80.));
  g.interrupt(84.);
  g.interrupt(90.);
  assert(g.page==page && g.owner==-1 && g.pinned(90.));
  g.changeLevel(true,91.);
  assert(g.page==Page::Dungeon && g.pinned(91.));
  g.changeLevel(false,92.);
  assert(g.page==Page::Realm && g.pinned(92.));
  g.reset();
  assert(g.page==Page::Closed && !g.pinned(100.));
  g.changeLevel(true,101.);
  assert(g.page==Page::Closed);
  assert(g.press(finger,page,false,102.));
  g.changeLevel(true,104.);
  assert(g.page==Page::Closed);
  assert(g.press(finger,page,false,110.));
  g.changeLevel(true,114.1);
  assert(g.page==Page::Dungeon && g.pinned(114.1));
  g.reset();

  // A tap can be the first input after both a missed up and a stalled frame.
  assert(g.press(finger,page,false,120.));
  assert(g.pinned(124.) && g.owner==finger);
  assert(g.press(3,Page::Closed,true,124.01));
  assert(g.page==Page::Closed && !g.release(finger,124.2));
 }
}

void targets(float w,float h)
{
 const FCryptHudLayout ui(w,h);
 const auto mini=ui.MapOrigin+ui.MapSize*.5;
 const Layout near(ui,0,0,false),town(ui,-20900,0,false),far(ui,0,-95000,false),dungeon(ui,0,0,true);
 const auto border=[&](FVector2D center,FVector2D size)
 {
  const auto a=center-size*.5,b=center+size*.5;
  int bars=0,gems=0;
  MapTrim::rectangle(a.X,a.Y,size.X,size.Y,ui.Scale,[&](float x,float y,float width,float height,MapTrim::Metal)
  {
   ++bars;
   assert(x>=0 && y>=0 && x+width<=w && y+height<=h);
   assert(width>0 && height>0);
   const float edge=3*ui.Scale;
   assert(x+width<=a.X+edge || x>=b.X-edge || y+height<=a.Y+edge || y>=b.Y-edge);
  },[&](float x,float y,float r)
  {
   ++gems;
   assert(r>0 && x-r>=0 && x+r<=w && y-r>=0 && y+r<=h);
   assert(x<=a.X || x>=b.X || y<=a.Y || y>=b.Y);
   assert(r<=.05f*size.Y && r<=.05f*size.X);
  });
  assert(bars==12 && gems==8);
 };
 border(mini,ui.MapSize);
 border(town.atlasCenter,FVector2D(1000,680)*town.atlasScale);
 border(far.center,FVector2D(far.worldWidth*1.008,far.worldHeight+.094*far.worldWidth));
 border(dungeon.center,dungeon.depthSize);
 assert(near.target(near.tab)==Page::Realm && near.target(mini)==Page::Realm);
 assert(town.target(town.tab)==Page::Realm && town.target(town.compass)==Page::Town);
 assert(town.target(town.hint)==Page::Town && town.atlasScale>0.);
 assert(far.target(mini)==Page::Realm && dungeon.target(mini)==Page::Dungeon);
 assert(far.onSheet(Page::Realm,far.center) && town.onSheet(Page::Town,town.atlasCenter));
 assert(dungeon.onSheet(Page::Dungeon,dungeon.center));
 for(auto p:{ui.Attack,ui.Bag,ui.Jump,ui.Skill,ui.CastSpell})
  for(const auto* view:{&near,&far,&town,&dungeon}) assert(view->target(p)==Page::Closed);

 // On nearly square phones the sheet can cover both stick centres.
 // Starting a drag anywhere in either circle must leave the map pinned.
 for(auto stick:{ui.LeftThumbCenter,ui.RightThumbCenter})
  for(int dx:{-1,0,1}) for(int dy:{-1,0,1})
  {
   const auto p=stick+FVector2D(dx,dy)*(ui.StickRadius*((dx && dy) ? .70 : .99));
   assert(ui.InStick(p));
   for(const auto* view:{&near,&far,&town,&dungeon})
   {
    assert(view->target(p)==Page::Closed);
    for(auto page:{Page::Realm,Page::Town,Page::Dungeon}) assert(!view->onSheet(page,p));
   }
  }
}

int main()
{
 std::uint8_t pixels[MapTrim::Side*MapTrim::Side*4];
 MapTrim::jewel(pixels);
 const int m=MapTrim::Side/2;
 assert(pixels[3]==0 && pixels[4*(m*MapTrim::Side+m)+3]==255);
 for(auto page:{Page::Realm,Page::Town,Page::Dungeon}) timing(page);
 for(int height:{360,480,540,720,900,1080,1440,1812})
  for(int ratio=100;ratio<=250;++ratio) targets(height*ratio/100.f,height);
 targets(1200,1080);
 targets(1600,1400);
 targets(2184,1968);
 targets(2160,1856);
 targets(2520,1080);
 std::cout<<"Map timing, interrupted holds, chart changes and stick clearance passed 1213 layouts.\n";
}
