#include "SwordSlot.h"
#include <cassert>
#include <climits>
#include <iostream>
#include <limits>

int main()
{
 using namespace CryptSkills;
 SwordSlot::Slot slot;
 Training earned;
 const Training& trial=Effective(earned,true);
 assert(slot.code()==0 && !slot.available(trial));
 for(int i=0;i<Count;++i)
 {
  if(SkillBook::isMagic(i))
  {
   for(int tier=0;tier<3;++tier)
   {
    assert(slot.assign(trial,1,1));
    assert(!slot.assign(trial,i,tier) && slot.code()==5);
    slot.restore(trial,1+i*3+tier);
    assert(slot.code()==0 && !slot.available(trial));
    SwordSlot::Drag attempt;
    assert(!attempt.begin(0,i,tier,0,0));
   }
   continue;
  }
  for(int rank=0;rank<=MaxRank;++rank)
  {
   earned.Ranks[i]=rank;
   const int highest=rank<10?-1:rank<25?0:rank<50?1:2;
   slot.clear();
   assert(slot.assign(earned,i,-1)==(highest>=0));
   assert(slot.tier==highest && slot.available(earned)==(highest>=0));
   for(int tier=0;tier<3;++tier)
   {
    const int code=1+i*3+tier;
    const bool unlocked=tier<=highest;
    const int before=slot.code();
    assert(slot.assign(earned,i,tier)==unlocked);
    assert(slot.code()==(unlocked?code:before));
    assert(slot.assign(trial,i,tier) && slot.code()==code);
    assert(slot.available(trial) && slot.available(earned)==unlocked);
    slot.restore(earned,code);
    assert(slot.code()==(unlocked?code:0));
    slot.restore(trial,code);
    assert(slot.skill==i && slot.tier==tier);
    assert(earned.Ranks[i]==rank);
   }
  }
  earned.Ranks[i]=0;
 }
 assert(earned.Available(1)==0);

 // Failed drops preserve the previous binding. Loading a different save,
 // including an old save with a missing slot, must never retain that binding.
 assert(slot.assign(trial,0,1));
 for(int i:{INT_MIN,-1,Count,INT_MAX})assert(!slot.assign(trial,i,-1));
 for(int t:{INT_MIN,-2,3,INT_MAX})assert(!slot.assign(trial,0,t));
 assert(!slot.assign(earned,1,-1) && slot.code()==2);
 slot.restore(trial,90);
 assert(slot.skill==static_cast<int>(Id::Siphon) && slot.tier==2);
 slot.restore(trial,91);
 assert(slot.skill==static_cast<int>(Id::Cleave) && slot.tier==0);
 slot.restore(trial,108);
 assert(slot.skill==static_cast<int>(Id::ArrowRain) && slot.tier==2);
 slot.restore(trial,109);
 assert(slot.skill==static_cast<int>(Id::Slide) && slot.tier==0);
 slot.restore(trial,114);
 assert(slot.skill==static_cast<int>(Id::Roll) && slot.tier==2);
 for(int code:{INT_MIN,-1,0,Count*3+1,INT_MAX})
 {
  assert(slot.assign(trial,0,1));
  slot.restore(trial,code);
  assert(slot.code()==0 && slot.skill==-1 && slot.tier==-1);
 }
 earned.Ranks[1]=25;
 assert(slot.assign(earned,1,1));
 assert(earned.Change(99,1,-1));
 assert(!slot.available(earned) && slot.available(trial));
 slot.restore(earned,slot.code());
 assert(slot.code()==0);

 SwordSlot::Drag drag;
 const float bad=std::numeric_limits<float>::quiet_NaN();
 assert(!drag.begin(-1,0,0,0,0));
 assert(!drag.begin(1,-1,0,0,0) && !drag.begin(1,Count,0,0,0));
 assert(!drag.begin(1,0,-2,0,0) && !drag.begin(1,0,3,0,0));
 assert(!drag.begin(1,0,0,bad,0) && !drag.begin(1,0,0,0,bad));
 assert(drag.begin(1,1,-1,10,10));
 assert(!drag.begin(2,2,1,5,5) && !drag.begin(1,2,1,5,5));
 drag.move(2,50,50,5);
 drag.move(1,50,50,-5);
 drag.move(1,50,50,bad);
 drag.move(1,bad,50,5);
 assert(drag.finger==1 && drag.skill==1 && drag.tier==-1 && !drag.moving && drag.x==10 && drag.y==10);
 drag.move(1,13,13,5);
 assert(!drag.moving);
 drag.move(1,13,14,5);
 assert(drag.moving && drag.x==13 && drag.y==14);
 drag.move(1,10,10,5);
 assert(drag.moving && slot.assign(earned,drag.skill,drag.tier) && slot.tier==0);

 // Loss of focus or closing the menu cancels the gesture without a drop.
 drag.cancel();
 drag.move(1,80,80,5);
 assert(drag.finger==-1 && drag.skill==-1 && drag.tier==-1 && !drag.moving);
 assert(drag.begin(0,static_cast<int>(Id::ArrowRain),2,0,0));
 drag.move(0,30,0,5);
 assert(drag.moving && !slot.assign(earned,drag.skill,drag.tier) && slot.code()==4);
 assert(slot.assign(trial,drag.skill,drag.tier) && slot.code()==108);
 drag.cancel();
 assert(slot.code()==108);
 std::cout<<(Count-Rows)*3<<" attack bindings, magic slot rejection, rank and trial gates, save codes and drag cancellation passed\n";
}
