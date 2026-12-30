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
 check({u.nearby(),u.internet(),u.left(),u.right(),u.back()});
 check({u.listing(),u.play(),u.stopHost()});
 check({u.row(0),u.row(1),u.row(2),u.row(3),u.returnToMode(),u.previous(),u.next(),u.manual()});
 std::vector<Box> entry{u.address(),u.code(),u.join(),u.editBack()};
 for(int i=0;i<12;++i) entry.push_back(u.key(i));
 check(entry);
 check({u.leave});
 assert(u.leave.y>h*.915f);

 FCoopMenu m;
 bool online=false,busy=false,connected=false,bag=false;
 double now=1.;
 const auto tap=[&](Box b)
 {
  return m.Press(b.x+.5*b.w,b.y+.5*b.h,w,h,connected,busy,bag,now,9,online);
 };
 assert(m.IsOpen());
 assert(tap(u.left())==Action::Consume && !m.IsOpen());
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
 assert(tap(u.right())==Action::Consume && m.Screen==Page::Mode);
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
 tap(u.right());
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
 std::cout<<"Co-op menus passed 1086 phone and foldable layouts.\n";
}
