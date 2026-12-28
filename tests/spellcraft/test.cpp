#include "Spellcraft.h"
#include "CryptSkills.h"
#include <cassert>
#include <iostream>
#include <limits>

using namespace Spellcraft;

static void spells()
{
 bool used[PlantCount]={};
 int prior=1;
 for(int i=0;i<SpellCount;++i)
 {
  const Entry& spell=Spells[i];
  assert(spell.level>=prior && spell.mana<=75 && spell.mana>0);
  prior=spell.level;
  Pouch p;
  bool recipe[PlantCount]={};
  for(int id:spell.needs)if(id!=-1)
  {
   assert(valid(id) && id!=Wood && !recipe[id]);
   recipe[id]=used[id]=true;
   p.count[id]=1;
  }
  assert(valid(spell.needs[0]));
  float mana=75.f;
  assert(!p.spend(i,spell.level-1,spell.mana,mana) && mana==75.f);
  assert(!p.spend(i,spell.level,0,mana) && mana==75.f);
  assert(!p.spend(i,spell.level,std::numeric_limits<float>::quiet_NaN(),mana));
  mana=spell.mana-.1f;
  assert(!p.spend(i,spell.level,spell.mana,mana) && mana==spell.mana-.1f);
  mana=75.f;
  for(int n:spell.needs)if(n!=-1)
  {
   --p.count[n];
   assert(p.missing(i)==n);
   assert(!p.spend(i,spell.level,spell.mana,mana) && mana==75.f);
   ++p.count[n];
  }
  assert(p.missing(i)==-1 && p.spend(i,spell.level,spell.mana,mana));
  assert(mana==75.f-spell.mana);
  for(int n:p.count)assert(n==0);
  assert(!p.spend(i,spell.level,spell.mana,mana));
 }
 for(int i=0;i<Wood;++i)assert(used[i]);
 assert(Spells[Tempest].level==10 && Spells[Storm].level>1);
 for(auto kind:{Wood,Chamomile,BloodMoss})
 {
  int level=1,experience=0;
  for(int n=0;n<100 && level<10;++n)CryptSkills::Award(level,experience,xp(kind));
  assert(level==10);
 }
}

int main()
{
 spells();
 Pouch p;
 assert(!p.canGather(-1) && !p.canGather(PlantCount));
 assert(!p.camp() && p.minute()==540);
 assert(p.canGather(BloodMoss) && !p.canGather(Mandrake) && !p.canGather(Nightshade));
 p.count[Wood]=2;
 p.minutes=1439.999;
 assert(!p.midnight() && p.camp() && p.minutes==1440 && p.count[Wood]==1);
 assert(p.canGather(Mandrake) && p.canGather(Nightshade) && !p.camp() && p.count[Wood]==1);
 p.minutes+=59.99;
 assert(p.midnight());
 p.minutes+=.01;
 assert(!p.midnight() && !p.canGather(Mandrake) && !p.canGather(Nightshade));
 assert(p.camp() && p.minutes==2880 && p.count[Wood]==0);
 assert(regrow(Mandrake)==Day && regrow(Nightshade)==Day && regrow(Wood)<Day);
 int gold=5;
 assert(!p.buy(-1,gold) && !p.buy(Mandrake,gold) && !p.buy(Wood,gold) && gold==5);
 assert(p.buy(Garlic,gold) && p.buy(Ginseng,gold) && gold==0 && !p.buy(Garlic,gold));
 float mp=75.f;
 assert(p.spend(Purify,3,18,mp) && mp==57.f && p.count[Garlic]==0 && p.count[Ginseng]==0);
 assert(!p.spend(-1,10,10,mp) && !p.spend(SpellCount,10,10,mp));
 p.count[Garlic]=Capacity;
 gold=90;
 assert(!p.canGather(Garlic) && !p.buy(Garlic,gold) && gold==90);
 Pouch restored;
 restored.load(p.count,PlantCount,p.minutes);
 assert(restored.count[Garlic]==Capacity && restored.minutes==2880);
 const int old[]={-3,1040,2};
 restored.load(old,3,-1.);
 assert(restored.count[Lavender]==0 && restored.count[Chamomile]==Capacity && restored.count[Bloodleaf]==2);
 assert(restored.count[Garlic]==0 && restored.minute()==540);
 restored.load(nullptr,0,std::numeric_limits<double>::quiet_NaN());
 assert(restored.minute()==540 && restored.count[Bloodleaf]==0);
 std::cout<<"Spellcraft passed: 15 herbs, 12 recipes, level gates, XP, midnight, wood, trade and saves.\n";
}
