#include "QuickSpells.h"
#include "GrimoireLayout.h"
#include "SpellAnimation.h"
#include <cassert>
#include <iostream>

int main()
{
 using namespace SpellShortcuts;
 using namespace Spellcraft;
 Bar bar;
 for(int i=0;i<Count;++i)assert(bar.at(i)==-1);
 assert(!bar.bind(-1,Ember,10) && !bar.bind(Count,Mend,10));
 assert(!bar.bind(0,SpellCount,10) && !bar.bind(0,-1,10));
 for(int s=0;s<SpellCount;++s)
 {
  const int index=s%Count;
  const int before=bar.at(index);
  assert(!bar.bind(index,s,Spells[s].level-1) && bar.at(index)==before);
  assert(bar.bind(index,s,Spells[s].level));
  assert(bar.at(index)==s && bar.find(s)==index);
 }
 assert(bar.bind(0,Tempest,10) && bar.at(0)==Tempest && bar.at(2)==Drain);
 assert(bar.bind(0,Tempest,10) && bar.at(2)==Drain);
 bar.clear(2);
 assert(bar.at(2)==-1 && bar.find(Drain)==-1);
 assert(bar.bind(2,Tempest,10) && bar.at(0)==-1);
 Bar loaded;
 loaded.load(bar.ids,Count,10);
 for(int i=0;i<Count;++i)assert(loaded.at(i)==bar.at(i));
 const int invalid[]={Ember,Tempest,Ember,-9,345,Mend};
 loaded.load(invalid,6,1);
 assert(loaded.at(0)==Ember && loaded.at(5)==Mend);
 for(int i:{1,2,3,4,6,7,8})assert(loaded.at(i)==-1);
 loaded.load(nullptr,0,10);
 for(int i=0;i<Count;++i)assert(loaded.at(i)==-1);
 for(float width:{720.f,1280.f,1536.f,2400.f})
 {
  const Grimoire::Layout page(width,720,true);
  const auto box=page.row(0);
  Gesture drag;
  drag.begin(3,Row,Ember,box.cx(),box.cy(),.19f*page.slot(0).w);
  drag.begin(1,Row,Mend,0,0,10);
  assert(drag.spell==Ember && !drag.move(1,50,50));
  assert(drag.move(3,box.cx()+2,box.cy()) && !drag.active());
  for(int i=0;i<Count;++i)
  {
   const auto s=page.slot(i);
   assert(drag.move(3,s.cx(),s.cy()) && drag.active());
   assert(page.slotAt(drag.x,drag.y)==i);
  }
  assert(drag.move(3,box.cx(),box.cy()) && drag.active());
  assert(page.slotAt(drag.x,drag.y)==-1);
  drag.reset();
  assert(!drag.pending() && !drag.move(3,0,0));
 }
 // A running caster may move several metres. The launch point must
 // stay locked after the hand opens, even as the wrist moves away.
 SpellAnimation::Palms palms;
 SpellAnimation::Frame strokes;
 const SpellAnimation::V target{7,0,1};
 for(int i=0;i<60;++i)
 {
  const float t=i/30.f;
  palms.record(t,{5*t,.2f,1.4f},{5*t,-.2f,1.3f});
  if(i>=11)assert(palms.released && std::abs(palms.launch.x-5*11/30.f)<.001f);
  SpellAnimation::sample(strokes,Ember,t,&target,1,&palms);
  if(t>=SpellAnimation::Duration)assert(strokes.empty());
  if(i==6)
  {
   bool right=false,left=false;
   for(auto seg:strokes)
   {
    if(seg.a.x==5*t && seg.a.y== .2f)right=true;
    if(seg.a.x==5*t && seg.a.y==-.2f)left=true;
   }
   assert(left && right);
  }
 }
 std::cout<<"All nine slots, twelve unlocks, reordering, saves, finger ownership and moving palm trails passed.\n";
}
