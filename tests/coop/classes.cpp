#include "HeroClasses.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <string_view>

using namespace HeroClasses;

// Saved indices, original kits and passives form the compatibility contract.
struct Starter
{
 const char* name;
 Weapon weapon;
 int spell,casts,arrows;
 Trait trait;
 float amount;
};
constexpr Starter expected[]={
 {"Knight",Weapon::Sword,Spellcraft::Mend,4,0,Trait::Armor,5.f},
 {"Berserker",Weapon::Axe,Spellcraft::Refresh,4,0,Trait::WeaponPower,.18f},
 {"Duelist",Weapon::Sword,Spellcraft::Refresh,5,0,Trait::WeaponPower,.15f},
 {"Lancer",Weapon::Spear,Spellcraft::Mend,4,0,Trait::WeaponPower,.18f},
 {"Ranger",Weapon::Bow,Spellcraft::Mend,3,20,Trait::WeaponPower,.15f},
 {"Rogue",Weapon::Sword,Spellcraft::Ember,4,0,Trait::Dexterity,7.f},
 {"Monk",Weapon::Fists,Spellcraft::Mend,7,0,Trait::WeaponPower,.35f},
 {"Scout",Weapon::Bow,Spellcraft::Ember,4,15,Trait::StaminaRegen,.30f},
 {"Mage",Weapon::Fists,Spellcraft::Ember,10,0,Trait::ManaCost,-.20f},
 {"Cleric",Weapon::Spear,Spellcraft::Mend,7,0,Trait::HealthRegen,.40f},
 {"Battlemage",Weapon::Sword,Spellcraft::Ember,6,0,Trait::Cooldown,-.15f},
 {"Druid",Weapon::Bow,Spellcraft::Mend,8,0,Trait::ManaRegen,.30f}
};
static_assert(Count==12 && Count==sizeof(expected)/sizeof(*expected));

struct Hero
{
 int id=-1,arrows=30,owned=17,spell=Spellcraft::Ember;
 Spellcraft::Pouch pouch;
 bool grant(int choice,bool existing)
 {
  return choose(choice,id,existing,pouch,arrows,owned,spell);
 }
};

static void rejected(Hero hero,int choice,bool existing)
{
 const Hero before=hero;
 assert(!hero.grant(choice,existing));
 assert(hero.id==before.id && hero.arrows==before.arrows && hero.owned==before.owned);
 assert(hero.spell==before.spell && hero.pouch.minutes==before.pouch.minutes);
 for(int i=0;i<Spellcraft::PlantCount;++i)assert(hero.pouch.count[i]==before.pouch.count[i]);
}

static void verify(int id)
{
 assert(valid(id));
 const auto& kit=expected[id];
 const auto& entry=get(id);
 assert(std::string_view(entry.name)==kit.name && *entry.role && *entry.kit && *entry.perk);
 assert(entry.weapon==kit.weapon && entry.spell==kit.spell && entry.casts==kit.casts && entry.arrows==kit.arrows);
 for(int t=0;t<=int(Trait::ManaRegen);++t)
  assert(bonus(id,Trait(t))==(Trait(t)==kit.trait?kit.amount:0.f));
 for(int w=0;w<=int(Weapon::Bow);++w)
  assert(power(id,w)==(kit.trait==Trait::WeaponPower && int(kit.weapon)==w?1.f+kit.amount:1.f));

 Hero fresh;
 assert(fresh.grant(id,false));
 assert(fresh.id==id && fresh.spell==kit.spell && fresh.arrows==30+kit.arrows);
 assert(fresh.owned==(17|(1<<int(kit.weapon))));
 // Allow mana to recover between casts. Each recipe must be usable at level one.
 const auto& art=Spellcraft::Spells[fresh.spell];
 const float cost=art.mana*(1.f+bonus(id,Trait::ManaCost));
 for(int n=0;n<=kit.casts;++n)
 {
  float mana=75.f;
  assert(fresh.pouch.spend(fresh.spell,1,cost,mana)==(n<kit.casts));
  assert(mana==(n<kit.casts?75.f-cost:75.f));
 }
 for(int count:fresh.pouch.count)assert(!count);

 // A saved hero who spent the entire kit cannot claim it again or switch.
 Hero saved=fresh;
 saved.arrows=0;
 saved.pouch.load(fresh.pouch.count,Spellcraft::PlantCount,968.5);
 for(int choice=0;choice<Count;++choice)
 {
  rejected(saved,choice,true);
  rejected(fresh,choice,false);
 }

 Hero legacy;
 legacy.owned|=1<<int(Weapon::Axe);
 legacy.spell=Spellcraft::Tempest;
 legacy.pouch.minutes=4111.;
 legacy.arrows=998;
 for(int i=0;i<Spellcraft::PlantCount;++i)legacy.pouch.count[i]=i+11;
 legacy.pouch.count[art.needs[0]]=Spellcraft::Capacity-1;
 const Hero before=legacy;
 assert(legacy.grant(id,true));
 assert(legacy.id==id && legacy.spell==before.spell && legacy.pouch.minutes==before.pouch.minutes);
 assert(legacy.arrows==std::min(999,before.arrows+kit.arrows));
 assert(legacy.owned==(before.owned|(1<<int(kit.weapon))));
 for(int i=0;i<Spellcraft::PlantCount;++i)
 {
  int count=before.pouch.count[i];
  for(int herb:art.needs)if(i==herb)count+=kit.casts;
  assert(legacy.pouch.count[i]==std::min(Spellcraft::Capacity,count));
 }
 rejected(legacy,id,true);
}

int main()
{
 for(int id:{std::numeric_limits<int>::min(),-2,-1,Count,Count+1,std::numeric_limits<int>::max()})
 {
  assert(!valid(id) && &get(id)==&Unassigned);
  for(int t=0;t<=int(Trait::ManaRegen);++t)assert(bonus(id,Trait(t))==0.f);
  for(int w=0;w<=int(Weapon::Bow);++w)assert(power(id,w)==1.f);
  rejected(Hero{},id,false);
  rejected(Hero{},id,true);
  Hero corrupt;
  corrupt.id=id;
  if(id!=-1)rejected(corrupt,0,true);
 }
 for(int id=0;id<Count;++id)verify(id);
 std::cout<<"All 12 starter classes passed kit, casting, passive, legacy and repeat-grant checks.\n";
}
