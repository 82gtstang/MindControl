#include "SkillBook.h"
#include "SkillAttack.h"
#include <cassert>
#include <iostream>
namespace
{
 bool closeTo(float a,float b){return std::abs(a-b)<.001f;}
}
int main()
{
 using namespace CryptSkills;
 namespace B=SkillBook;
 static_assert(B::complete() && B::index(-1,0)==-1 && B::index(0,Rows)==-1);
 for(int row=0;row<Rows;++row)
 {
  assert(SwordSlot::isSword(B::index(0,row)));
  assert(SwordSlot::isBow(B::index(1,row)));
  assert(B::isMagic(B::index(4,row)));
 }
 for(int n=0;n<3;++n)
 {
  assert(B::index(0,n)==int(Id::Cleave)+n);
  assert(B::index(1,n)==int(Id::SplitShot)+n);
 }
 assert(B::recipe(int(Id::Fire),Spellcraft::Mend)==Spellcraft::Ember);
 assert(B::recipe(int(Id::Storm),Spellcraft::Ember)==Spellcraft::Tempest);
 assert(B::recipe(int(Id::Chain),Spellcraft::Mend)==Spellcraft::Storm);
 assert(B::recipe(int(Id::Reach),Spellcraft::Mend)==Spellcraft::Ember);
 assert(B::recipe(int(Id::Reach),Spellcraft::Drain)==Spellcraft::Drain);
 assert(B::recipe(-1,Spellcraft::Ward)==Spellcraft::Ward);
 Training earned;
 const auto& maxed=Effective(earned,true);
 assert(closeTo(B::power(maxed,Spellcraft::Ember),51.f));
 assert(closeTo(B::power(maxed,Spellcraft::Storm),42.f));
 assert(closeTo(B::power(maxed,Spellcraft::Tempest),120.f));
 assert(closeTo(B::power(maxed,Spellcraft::Drain),65.f));
 assert(closeTo(B::chainPower(maxed),29.75f));
 assert(closeTo(B::cooldown(earned),1.05f) && closeTo(B::cooldown(maxed),.5625f));
 for(int spell=0;spell<Spellcraft::SpellCount;++spell)
 {
  assert(B::applies(Id::Reach,spell)==Spellcraft::targeted(spell));
  assert(B::applies(Id::Focus,spell) && B::applies(Id::Haste,spell));
  assert(B::applies(Id::Fire,spell)==(spell==Spellcraft::Ember));
  assert(B::applies(Id::Storm,spell)==(spell==Spellcraft::Storm || spell==Spellcraft::Tempest));
  assert(B::applies(Id::Chain,spell)==(spell==Spellcraft::Storm));
  assert(closeTo(B::range(maxed,spell),B::range(earned,spell)*1.4f));
  for(int i=0;i<Count;++i)
  {
   if(B::isMagic(i))assert(B::applies(Id(i),B::recipe(i,spell)));
   else assert(!B::applies(Id(i),spell));
  }
  const auto& art=Spellcraft::Spells[spell];
  const float cost=B::mana(maxed,spell);
  assert(closeTo(cost,.65f*art.mana));
  Spellcraft::Pouch bag;
  float pool=75.f;
  assert(!bag.spend(spell,art.level,cost,pool) && pool==75.f);
  for(int item:art.needs)if(item>=0)bag.count[item]=1;
  assert(!bag.spend(spell,art.level-1,cost,pool) && pool==75.f);
  assert(bag.spend(spell,art.level,cost,pool) && closeTo(pool,75.f-cost));
  for(int item:art.needs)if(item>=0)assert(bag.count[item]==0);
 }
 std::cout<<"Sword and Bow first, unique ranks, 12 spellbook recipes and six Magic tracks passed\n";
}
