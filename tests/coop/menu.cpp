#include "CoopMenu.h"
#include <cassert>
#include <iostream>
#include <vector>

using namespace CoopUI;

static void verify(float w,float h)
{
 const Layout u(w,h);
 const auto check=[&](std::vector<Box> controls)
 {
  for(const auto& box:controls)
  {
   assert(box.x>=0 && box.y>=0 && box.x+box.w<=w && box.y+box.h<=h);
   assert(box.w>0 && box.h>0);
   for(const auto& other:controls)
    if(&box!=&other)
     assert(box.x+box.w<=other.x || other.x+other.w<=box.x ||
            box.y+box.h<=other.y || other.y+other.h<=box.y);
  }
 };
 check({u.title(0),u.title(1),u.title(2),u.title(3)});
 check({u.nearby(),u.internet(),u.left(),u.right(),u.back()});
 check({u.listing(),u.play(),u.stopHost()});
 check({u.row(0),u.row(1),u.row(2),u.row(3),u.returnToMode(),u.previous(),u.next(),u.manual()});
 std::vector<Box> entry{u.address(),u.code(),u.join(),u.editBack()};
 for(int i=0;i<12;++i) entry.push_back(u.key(i));
 check(entry);
 check({u.leave});
 assert(u.leave.y>h*.915f);

 std::vector<Box> classes{u.classBack(),u.skipClass(),u.confirmClass()};
 for(int i=0;i<HeroClasses::Count;++i) classes.push_back(u.heroClass(i));
 check(classes);
 for(const auto& area:classes)
 {
  assert(area.w>=.17f*h && area.h>=.115f*h);
  assert(area.x>u.panel.x && area.x+area.w<u.panel.x+u.panel.w);
  assert(area.y>u.panel.y && area.y+area.h<u.panel.y+u.panel.h);
 }

 FCoopMenu m;
 HeroState hero{-1,false,false};
 bool online=false,busy=false,connected=false,bag=false;
 double now=1.;
 const auto tap=[&](Box b)
 {
  return m.Press(b.x+.5*b.w,b.y+.5*b.h,w,h,connected,busy,bag,now,9,online,hero);
 };
 // Startup events can precede the next-tick load of the player's save.
 for(int i=0;i<4;++i)assert(tap(u.title(i))==Action::Consume && m.Screen==Page::Title);
 for(bool coop:{false,true})
 {
  const auto mode=u.title(coop?RealmUI::StartMenu::Coop:RealmUI::StartMenu::Play);
  const auto next=coop?Page::Mode:Page::Playing;
  for(bool existing:{false,true})
  {
   hero={-1,existing,true};
   m.Reset();
   assert(tap(mode)==Action::Consume && m.Screen==Page::Classes);
   assert(tap(u.heroClass(7))==Action::Consume && m.ClassIndex==7);
   assert(tap(u.classBack())==Action::Consume && m.Screen==Page::Title);
   assert(tap(mode)==Action::Consume && m.ClassIndex==0);
   assert(tap(u.skipClass())==Action::Consume);
   assert(m.Screen==(existing?next:Page::Classes));
   for(int i=0;i<HeroClasses::Count;++i)
   {
    m.Reset();
    assert(tap(mode)==Action::Consume && m.Screen==Page::Classes);
    assert(tap(u.heroClass(i))==Action::Consume && m.ClassIndex==i);
    assert(tap(u.heroClass(i))==Action::Consume && m.Screen==Page::Classes);
    hero.ready=false;
    assert(tap(u.confirmClass())==Action::Consume && m.Screen==Page::Classes);
    hero.ready=true;
    assert(tap(u.confirmClass())==Action::ChooseClass && m.ClassIndex==i);
    assert(m.Screen==Page::Classes); // Wait for the hero to accept the choice.
    hero.assigned=i;
    assert(tap(u.confirmClass())==Action::Consume);
    m.ContinueFromTitle();
    assert(m.Screen==next);
    m.Reset();
    assert(tap(mode)==Action::Consume && m.Screen==next);
    hero.assigned=-1;
   }
  }
 }
 hero={0,true,true};
 m.Reset();
 assert(m.IsOpen());
 assert(tap(u.title(2))==Action::Options && m.Screen==Page::Title && m.TitleRow==2);
 assert(tap(u.title(3))==Action::Quit && m.Screen==Page::Title && m.TitleRow==3);
 assert(tap(u.title(0))==Action::Consume && !m.IsOpen());
 assert(tap(u.right())==Action::Pass);
 bag=true;
 assert(tap(u.leave)==Action::Consume && m.bFromGame);
 assert(tap(u.right())==Action::Consume && !m.IsOpen());
 assert(tap(u.leave)==Action::Consume && m.bFromGame);
 assert(tap(u.left())==Action::Host);
 busy=true;
 assert(tap(u.listing())==Action::ToggleList);
 assert(tap(u.play())==Action::Consume && !m.IsOpen());
 assert(tap(u.leave)==Action::Consume && m.bFromGame);
 assert(tap(u.listing())==Action::ToggleList);
 assert(tap(u.stopHost())==Action::Stop && !m.IsOpen());
 bag=busy=false;
 m.Reset();
 assert(tap(u.title(1))==Action::Consume && m.Screen==Page::Mode);
 assert(tap(u.internet())==Action::Consume && !m.bOnline);
 assert(tap(u.left())==Action::Host);
 busy=true;
 assert(tap(u.listing())==Action::ToggleList);
 assert(tap(u.stopHost())==Action::Stop && m.IsOpen());
 busy=false;
 assert(tap(u.right())==Action::Browse);
 assert(tap(u.next())==Action::Consume && m.Offset==4);
 assert(tap(u.row(3))==Action::SelectRoom && m.Offset+m.Selected==7);
 assert(tap(u.next())==Action::Consume && m.Offset==8);
 assert(tap(u.row(1))==Action::Consume);
 m.FitList(3);
 assert(m.Offset==0);
 assert(tap(u.manual())==Action::Manual);
 assert(tap(u.join())==Action::Consume);
 for(char c:std::string("192.168.1.35"))
  tap(u.key(c=='.'?9:c=='0'?10:c-'1'));
 assert(m.Address=="192.168.1.35");
 tap(u.code());
 for(int i=0;i<8;++i) tap(u.key(i));
 assert(m.Code=="123456");
 tap(u.key(11));
 assert(!m.Ready());
 tap(u.key(10));
 assert(tap(u.join())==Action::Join && m.Code=="123450");
 busy=true;
 assert(tap(u.key(11))==Action::Consume && m.Code=="123450");
 assert(tap(u.back())==Action::Stop);
 busy=false;
 assert(tap(u.editBack())==Action::Browse && m.Code.empty());
 assert(tap(u.returnToMode())==Action::Stop);
 online=true;
 assert(tap(u.internet())==Action::Stop && m.bOnline);
 assert(tap(u.left())==Action::Host);
 busy=true;
 assert(tap(u.play())==Action::Consume && !m.IsOpen() && m.bOnline);
 bag=true;
 assert(tap(u.leave)==Action::Consume && m.IsOpen() && m.bOnline);
 assert(tap(u.stopHost())==Action::Stop && !m.IsOpen());
 busy=bag=false;
 m.Reset();
 tap(u.title(1));
 tap(u.internet());
 assert(tap(u.right())==Action::Browse && m.bOnline);
 assert(tap(u.manual())==Action::Browse && m.Screen==Page::Nearby);
 assert(tap(u.row(0))==Action::SelectRoom);
 m.Close();
 connected=busy=true;
 assert(m.bOnline && tap(u.leave)==Action::Pass);
 bag=true;
 assert(tap(u.leave)==Action::Consume);
 now+=5.;
 assert(tap(u.leave)==Action::Consume);
 assert(tap(u.leave)==Action::Stop);
 m.Reset();
 assert(m.IsOpen() && !m.bOnline);
}

int main()
{
 for(int h:{360,540,720,1080,1768,1968})
  for(int ratio=100;ratio<=280;++ratio) verify(h*ratio/100.f,float(h));
 std::cout<<"Hero class and co-op menus passed 1086 phone and foldable layouts.\n";
}
