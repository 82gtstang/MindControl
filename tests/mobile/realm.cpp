#include "GamepadControls.h"
#include "RealmPaint.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace RealmUI;

static bool apart(const Box& a,const Box& b)
{
 const float e=.01f;
 return a.x+a.w<=b.x+e || b.x+b.w<=a.x+e || a.y+a.h<=b.y+e || b.y+b.h<=a.y+e;
}

static void layout(float w,float h)
{
 FRealmMenu menu;
 menu.RateMask=15;
 for(Page page:{Page::Pause,Page::Panel,Page::Graphics,Page::Sound,Page::Controls})
 {
  menu.Open(page,false);
  const float k=menu.Scale(w,h);
  const auto items=menu.Items(w,h);
  assert(!items.empty());
  for(const auto& item:items)
  {
   const Box b=item.touch;
   assert(b.x>=-.01f && b.y>=-.01f && (b.x+b.w)*k<=w+.1f && (b.y+b.h)*k<=h+.1f);
   // Room for a fingertip on a phone. The short side of a foldable is about
   // twice as long, so half of that share is the same size in the hand.
   assert(b.h*k>=(w/h>1.7f?.074f:.040f)*h && b.w*k>=(w/h>1.7f?.085f:.048f)*h);
   for(const auto& other:items)assert(&item==&other || apart(b,other.touch));
  }
  // Every control can be reached from every other one with the D-pad.
  std::set<int> seen{0};
  std::vector<int> queue{0};
  while(!queue.empty())
  {
   const Box b=items[queue.back()].box;
   queue.pop_back();
   for(const auto& d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}})
   {
    const int next=FRealmMenu::Step(items,b.x+b.w*.5,b.y+b.h*.5,d[0],d[1]);
    if(next>=0 && seen.insert(next).second)queue.push_back(next);
   }
  }
  assert(seen.size()==items.size());
  // The drawing stays finite, in whole triangles, and uses the sheets it says.
  RealmPaint::Painter paint(k);
  RealmPaint::RealmWords words;
  words.focus=1;words.now=2.;words.fps=60;words.note="Saved.";
  RealmPaint::realm(paint,menu,w,h,words);
  int total=0;
  for(const auto& run:paint.runs){assert(run.first==total && run.count%3==0);total+=run.count;}
  assert(total==int(paint.dots.size()) && total>3000);
  for(const auto& d:paint.dots)
  {
   assert(std::isfinite(d.x) && std::isfinite(d.y) && d.u>=-.001f && d.u<=1.001f && d.v>=-.001f && d.v<=1.001f);
   assert(d.ink.a>=0.f && d.ink.a<=1.f);
  }
 }
 const StartMenu start(w,h);
 RealmPaint::Painter paint(start.frame.scale);
 RealmPaint::start(paint,start,{});
 assert(!paint.dots.empty() && paint.runs.front().sheet==RealmPaint::Sheet::Dawn);
 for(const auto& d:paint.dots)assert(std::isfinite(d.x) && std::isfinite(d.y));
}

static void behaviour()
{
 constexpr float w=2400.f,h=1080.f;
 FRealmMenu m;
 double now=10.;
 const auto find=[&](Kind kind,int row,int option)
 {
  for(const auto& item:m.Items(w,h))if(item.kind==kind && item.row==row && item.option==option)return item;
  assert(false);
  return Item{};
 };
 const auto tap=[&](Kind kind,int row=0,int option=0)
 {
  const Box b=find(kind,row,option).box;
  const float k=m.Scale(w,h);
  const auto e=m.Press(0,(b.x+b.w*.5)*k,(b.y+b.h*.5)*k,w,h,now);
  m.Release(0);
  return e.change;
 };
 // The first run looks the way the game always has.
 assert(!m.IsOpen() && m.Preset()==2 && m.LookScale()==1.f && m.ButtonScale()==1.f && m.Brightness()==1.f);
 assert(m.Press(0,5,5,w,h,now).change==Change::None);

 // A 60 Hz phone has no use for Ultra and cannot pick 90 or 120.
 m.Open(Page::Graphics,true);
 assert(tap(Kind::Preset,0,3)==Change::Used && m.Preset()==2);
 assert(tap(Kind::Pick,Rate,3)==Change::Used && m.Picture[Rate]==1);
 m.RateMask=7;
 assert(tap(Kind::Preset,0,3)==Change::Picture && m.Preset()==3 && m.Picture[Rate]==2);
 m.RateMask=15;
 assert(tap(Kind::Preset,0,3)==Change::Picture && m.Picture[Rate]==3);
 for(int i:{0,1,2})
 {
  assert(tap(Kind::Preset,0,i)==Change::Picture && m.Preset()==i);
  assert(m.Picture[Resolution]==PresetValues[i][Resolution]);
 }
 // Brightness and the counter are personal. A preset leaves them alone.
 m.SetPicture(Bright,70);m.SetPicture(Counter,1);
 tap(Kind::Preset,0,0);
 assert(m.Preset()==0 && m.Picture[Bright]==70 && m.Picture[Counter]==1);
 assert(tap(Kind::Pick,Glow,1)==Change::Picture && m.Preset()==-1);
 assert(tap(Kind::Pick,Glow,1)==Change::Used);
 assert(tap(Kind::Reset)==Change::Picture && m.Preset()==2 && m.Picture[Bright]==50);

 // Drag a slider past both ends. A second finger cannot take it over.
 const Box bar=find(Kind::Slide,Resolution,0).box;
 const float k=m.Scale(w,h);
 const double y=(bar.y+bar.h*.5)*k;
 assert(m.Press(4,(bar.x+bar.w*.5)*k,y,w,h,now).change==Change::Picture && m.Picture[Resolution]==75);
 assert(m.Press(5,(bar.x+bar.w-20)*k,y,w,h,now).change==Change::Used && m.Picture[Resolution]==75);
 assert(m.Move(5,0,w,h).change==Change::Used && m.Picture[Resolution]==75);
 assert(m.Move(4,-500,w,h).change==Change::Picture && m.Picture[Resolution]==50);
 assert(m.Move(4,-600,w,h).change==Change::Used);
 assert(m.Move(4,9000,w,h).change==Change::Picture && m.Picture[Resolution]==100);
 m.Release(4);
 assert(m.Move(4,-500,w,h).change==Change::Used && m.Picture[Resolution]==100);

 // Back from the start menu closes. Back in the game returns to Pause.
 assert(tap(Kind::Tab,0,1)==Change::Used && m.Screen==Page::Sound);
 assert(tap(Kind::Tab,0,2)==Change::Used && m.Screen==Page::Controls);
 assert(tap(Kind::Pick,Flip,1)==Change::Control && m.Control[Flip]==1);
 assert(tap(Kind::Reset)==Change::Control && m.Control[Flip]==0);
 m.Turn(1);assert(m.Screen==Page::Graphics);
 m.Turn(-1);assert(m.Screen==Page::Controls);
 assert(tap(Kind::Back)==Change::Used && !m.IsOpen());
 m.Open(Page::Pause,false);
 assert(tap(Kind::Act,OpenGraphics)==Change::Used && m.Screen==Page::Panel);
 assert(tap(Kind::Preset,0,1)==Change::Picture && m.Preset()==1);
 assert(tap(Kind::More)==Change::Used && m.Screen==Page::Graphics);
 assert(tap(Kind::Back)==Change::Used && m.Screen==Page::Pause && m.Selected==OpenGraphics);
 tap(Kind::Act,OpenGraphics);
 assert(tap(Kind::Done)==Change::Used && m.Screen==Page::Pause);
 assert(tap(Kind::Act,OpenSound)==Change::Used && m.Screen==Page::Sound);
 const Box music=find(Kind::Slide,1,0).box;
 const auto e=m.Press(0,(music.x+1)*m.Scale(w,h),(music.y+20)*m.Scale(w,h),w,h,now);
 assert(e.change==Change::Sound && e.row==1 && m.Sound[1]==0);
 m.Release(0);
 m.Back();
 assert(tap(Kind::Act,Act::Save)==Change::Save && m.Screen==Page::Pause);

 // Leaving needs a second tap within four seconds, with nothing in between.
 assert(tap(Kind::Act,Act::Leave)==Change::Used);
 now+=5.;
 assert(tap(Kind::Act,Act::Leave)==Change::Used);
 assert(tap(Kind::Act,Act::Save)==Change::Save);
 assert(tap(Kind::Act,Act::Leave)==Change::Used);
 m.Press(0,3,3,w,h,now);
 assert(tap(Kind::Act,Act::Leave)==Change::Used);
 assert(tap(Kind::Act,Act::Leave)==Change::Leave);
 assert(tap(Kind::Act,Act::Resume)==Change::Resume && !m.IsOpen());
}

static void pad()
{
 constexpr float w=1600.f,h=720.f;
 FRealmMenu m;
 double x=0,y=0;
 m.Open(Page::Pause,false);
 m.Home(x,y,w,h);
 assert(m.Selected==0);
 for(int i=1;i<Acts;++i){m.Pad(x,y,0,1,w,h);assert(m.Selected==i);}
 m.Pad(x,y,0,1,w,h);
 assert(m.Selected==Acts-1);
 m.Pad(x,y,0,-1,w,h);
 assert(m.Selected==Act::Save && m.Press(HeroPad::Pointer,x,y,w,h,1.).change==Change::Save);

 m.Open(Page::Controls,true);
 m.Home(x,y,w,h);
 m.Control[Look]=33;
 assert(m.Pad(x,y,1,0,w,h).change==Change::Control && m.Control[Look]==35);
 m.Control[Look]=33;
 assert(m.Pad(x,y,-1,0,w,h).change==Change::Control && m.Control[Look]==30);
 // Pressing A on a slider does not move it.
 m.Press(HeroPad::Pointer,x,y,w,h,1.);
 assert(m.Control[Look]==30);
 m.Release(HeroPad::Pointer);
 for(int i=0;i<40;++i)m.Pad(x,y,1,0,w,h);
 assert(m.Control[Look]==100);
 for(int i=0;i<4;++i)m.Pad(x,y,0,1,w,h);
 const int at=m.Under(x,y,w,h);
 assert(at>=0 && m.Items(w,h)[at].row==Shake);
}

int main()
{
 int count=0;
 for(int height:{360,720,1080,1440,1812})
  for(int ratio=100;ratio<=260;ratio+=2){layout(height*ratio/100.f,float(height));++count;}
 behaviour();
 pad();
 std::cout<<"Start menu, options, pause and graphics panel passed "<<count<<" phone and foldable layouts.\n";
}
