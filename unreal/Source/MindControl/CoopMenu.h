#pragma once

#include <algorithm>
#include <string>
#include "HeroClasses.h"
#include "MenuFrame.h"

// The renderer and touch handler share exactly the same viewport rectangles.
namespace CoopUI
{
inline constexpr int Rows=4;
inline constexpr int ClassColumns=4,ClassRows=3;
static_assert(HeroClasses::Count==ClassColumns*ClassRows);

struct HeroState
{
 int assigned;
 bool hasAdventure,ready;
};

struct Layout
{
 Box panel,leave;
 RealmUI::StartMenu start;
 Layout(float width,float height):start(width,height)
 {
  const float w=std::min(width*.92f,height*1.35f);
  panel={(width-w)*.5f,height*.055f,w,height*.89f};
  // Under the satchel and inn panel, clear of their last row and save buttons.
  leave={width*.34f,height*.918f,width*.32f,height*.068f};
 }
 Box title(int row) const {return start.frame.pixels(start.row(row));}
 Box left() const {return panel.part(.065f,.435f,.42f,.245f);}
 Box right() const {return panel.part(.515f,.435f,.42f,.245f);}
 Box heroClass(int index) const
 {
  return panel.part(.081f+.225f*(index%ClassColumns),.139f+.139f*(index/ClassColumns),.215f,.13f);
 }
 Box classBack() const {return panel.part(.034f,.826f,.192f,.139f);}
 Box skipClass() const {return panel.part(.24f,.826f,.266f,.139f);}
 Box confirmClass() const {return panel.part(.52f,.826f,.446f,.139f);}
 Box nearby() const {return panel.part(.18f,.195f,.31f,.135f);}
 Box internet() const {return panel.part(.51f,.195f,.31f,.135f);}
 Box back() const {return panel.part(.33f,.785f,.34f,.145f);}
 Box stopHost() const {return panel.part(.065f,.785f,.35f,.145f);}
 Box play() const {return panel.part(.435f,.785f,.50f,.145f);}
 Box listing() const {return panel.part(.125f,.44f,.75f,.14f);}
 Box row(int index) const {return panel.part(.055f,.21f+.131f*index,.89f,.115f);}
 Box returnToMode() const {return panel.part(.055f,.795f,.183f,.14f);}
 Box previous() const {return panel.part(.255f,.795f,.13f,.14f);}
 Box next() const {return panel.part(.50f,.795f,.13f,.14f);}
 Box manual() const {return panel.part(.647f,.795f,.298f,.14f);}
 Box address() const {return panel.part(.045f,.245f,.455f,.145f);}
 Box code() const {return panel.part(.045f,.465f,.455f,.145f);}
 Box editBack() const {return panel.part(.045f,.795f,.205f,.15f);}
 Box join() const {return panel.part(.265f,.795f,.235f,.15f);}
 Box key(int index) const
 {
  return panel.part(.536f+.143f*(index%3),.168f+.198f*(index/3),.131f,.18f);
 }
};

enum class Page { Title, Classes, Mode, Nearby, Entry, Playing };
enum class Action { Pass, Consume, ChooseClass, Host, Join, Stop, ToggleList, Browse, Manual, SelectRoom, Options, Quit };
}

struct FCoopMenu
{
 CoopUI::Page Screen=CoopUI::Page::Title;
 std::string Address,Code,BrowseFailure;
 bool bCode=false,bShowStatus=true,bOnline=false,bFromGame=false;
 double LeaveUntil=0.;
 int Offset=0,Selected=-1;
 int ClassIndex=0;
 int TitleRow=0;
 bool bNextCoop=false;
 bool bResumeBrowse=false;
 std::string Displayed[CoopUI::Rows];

 void FitList(int count)
 {
  while(Offset>=count && Offset>0) Offset-=CoopUI::Rows;
 }

 bool IsOpen() const {return Screen!=CoopUI::Page::Playing;}
 void Reset() {*this=FCoopMenu{};}
 void Close() {const bool online=bOnline;Reset();bOnline=online;Screen=CoopUI::Page::Playing;}
 void ContinueFromTitle()
 {
  if(bNextCoop){Screen=CoopUI::Page::Mode;bShowStatus=false;}
  else Close();
 }
 bool Ready() const
 {
  return !Address.empty() && Address.back()!='.' &&
         std::count(Address.begin(),Address.end(),'.')==3 && Code.size()==6;
 }

 void Type(int index)
 {
  bShowStatus=false;
  auto& field=bCode?Code:Address;
  if(index==11)
  {
   if(!field.empty()) field.pop_back();
   return;
  }
  if(index==9)
  {
   if(bCode){bCode=false;return;}
   if(!Address.empty() && Address.back()!='.' && std::count(Address.begin(),Address.end(),'.')<3)
    Address.push_back('.');
   return;
  }
  if(bCode && Code.size()>=6) return;
  if(!bCode)
  {
   const auto dot=Address.rfind('.');
   const auto octet=dot==std::string::npos?0:dot+1;
   if(Address.size()-octet>=3) return;
  }
  field.push_back(index==10?'0':char('1'+index));
 }

 CoopUI::Action Press(double x,double y,float w,float h,bool connected,bool busy,bool bag,double now,int rooms,bool internet,
                      CoopUI::HeroState hero)
 {
  using namespace CoopUI;
  const Layout ui(w,h);
  if(!hero.ready) return Action::Consume;
  if(!IsOpen())
  {
   if(bag && ui.leave.hit(x,y))
   {
    if(!connected)
    {
     bFromGame=true;
     Screen=Page::Mode;
     return Action::Consume;
    }
    if(now<LeaveUntil) return Action::Stop;
    LeaveUntil=now+4.;
    return Action::Consume;
   }
   LeaveUntil=0.;
   return Action::Pass;
  }
  if(busy)
  {
   if(Screen==Page::Mode)
   {
    if(ui.listing().hit(x,y)) return Action::ToggleList;
    if(ui.play().hit(x,y)) Close();
    else if(ui.stopHost().hit(x,y)){if(bFromGame) Close();return Action::Stop;}
    return Action::Consume;
   }
   return ui.back().hit(x,y)?Action::Stop:Action::Consume;
  }
  if(Screen==Page::Title)
  {
   using Start=RealmUI::StartMenu;
   for(int i=0;i<Start::Rows;++i)
   {
    if(!ui.title(i).hit(x,y)) continue;
    TitleRow=i;
    if(i==Start::Options) return Action::Options;
    if(i==Start::Quit) return Action::Quit;
    bNextCoop=i==Start::Coop;
    if(HeroClasses::valid(hero.assigned)) ContinueFromTitle();
    else Screen=Page::Classes;
    break;
   }
  }
  else if(Screen==Page::Classes)
  {
   if(ui.classBack().hit(x,y)) Reset();
   else if(hero.hasAdventure && ui.skipClass().hit(x,y)) ContinueFromTitle();
   else if(ui.confirmClass().hit(x,y) && !HeroClasses::valid(hero.assigned) && HeroClasses::valid(ClassIndex))
    return Action::ChooseClass;
   else
    for(int i=0;i<HeroClasses::Count;++i)
     if(ui.heroClass(i).hit(x,y)) ClassIndex=i;
  }
  else if(Screen==Page::Mode)
  {
   if(internet && (ui.nearby().hit(x,y) || ui.internet().hit(x,y)))
   {
    bOnline=ui.internet().hit(x,y);
    bShowStatus=false;
    return Action::Stop;
   }
   if(ui.left().hit(x,y)){bShowStatus=true;return Action::Host;}
   if(bFromGame)
   {
    if(ui.right().hit(x,y)) Close();
    return Action::Consume;
   }
   if(ui.right().hit(x,y)){Screen=Page::Nearby;bShowStatus=true;return Action::Browse;}
   if(ui.back().hit(x,y)){Reset();return Action::Stop;}
  }
  else if(Screen==Page::Nearby)
  {
   if(ui.returnToMode().hit(x,y))
   {
    const bool online=bOnline;
    Reset();
    bOnline=online;
    Screen=Page::Mode;
    return Action::Stop;
   }
   if(ui.manual().hit(x,y))
   {
    if(bOnline){BrowseFailure.clear();return Action::Browse;}
    Reset();Screen=Page::Entry;bShowStatus=false;return Action::Manual;
   }
   if(ui.previous().hit(x,y) && Offset>0) Offset-=Rows;
   if(ui.next().hit(x,y) && Offset+Rows<rooms) Offset+=Rows;
   for(int i=0;i<Rows;++i)
   {
    if(ui.row(i).hit(x,y) && i+Offset<rooms)
    {
     Selected=i;
     return Action::SelectRoom;
    }
   }
  }
  else if(Screen==Page::Entry)
  {
   if(ui.editBack().hit(x,y)){Reset();Screen=Page::Nearby;bShowStatus=false;return Action::Browse;}
   if(ui.address().hit(x,y)) bCode=false;
   if(ui.code().hit(x,y)) bCode=true;
   for(int i=0;i<12;++i) if(ui.key(i).hit(x,y)) Type(i);
   if(ui.join().hit(x,y) && Ready()){bShowStatus=true;return Action::Join;}
  }
  return Action::Consume;
 }
};
