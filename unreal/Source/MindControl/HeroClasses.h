#pragma once
#include "Spellcraft.h"

// Class IDs are saved by position. Append to this list without moving existing entries.
// A class is independent of earned ranks, refunds and the optional all-skills trial.
namespace HeroClasses
{
 enum class Weapon { Fists, Sword, Axe, Spear, Bow };
 enum class Trait { None, Armor, WeaponPower, Dexterity, StaminaRegen, ManaCost, HealthRegen, Cooldown, ManaRegen };
 struct Entry
 {
  const char *name,*role,*perk,*kit;
  Weapon weapon;
  int spell,casts,arrows;
  Trait trait;
  float amount;
 };
 inline constexpr Entry List[]={
  {"Knight","Armored defender","+5 armor","Sword  /  Mend supplies x4",
   Weapon::Sword,Spellcraft::Mend,4,0,Trait::Armor,5.f},
  {"Berserker","Heavy hitter","+18% axe damage","Axe  /  Second wind supplies x4",
   Weapon::Axe,Spellcraft::Refresh,4,0,Trait::WeaponPower,.18f},
  {"Duelist","Sword specialist","+15% sword damage","Sword  /  Second wind supplies x5",
   Weapon::Sword,Spellcraft::Refresh,5,0,Trait::WeaponPower,.15f},
  {"Lancer","Reach fighter","+18% spear damage","Spear  /  Mend supplies x4",
   Weapon::Spear,Spellcraft::Mend,4,0,Trait::WeaponPower,.18f},
  {"Ranger","Marksman","+15% bow damage","Bow  /  +20 arrows  /  Mend supplies x3",
   Weapon::Bow,Spellcraft::Mend,3,20,Trait::WeaponPower,.15f},
  {"Rogue","Agile skirmisher","+7 dexterity","Sword  /  Ember supplies x4",
   Weapon::Sword,Spellcraft::Ember,4,0,Trait::Dexterity,7.f},
  {"Monk","Unarmed fighter","+35% unarmed damage","Fists  /  Mend supplies x7",
   Weapon::Fists,Spellcraft::Mend,7,0,Trait::WeaponPower,.35f},
  {"Scout","Mobile archer","+30% stamina regeneration","Bow  /  +15 arrows  /  Ember supplies x4",
   Weapon::Bow,Spellcraft::Ember,4,15,Trait::StaminaRegen,.30f},
  {"Mage","Arcane caster","Spells cost 20% less mana","Fists  /  Ember supplies x10",
   Weapon::Fists,Spellcraft::Ember,10,0,Trait::ManaCost,-.20f},
  {"Cleric","Self-healer","+40% health regeneration","Spear  /  Mend supplies x7",
   Weapon::Spear,Spellcraft::Mend,7,0,Trait::HealthRegen,.40f},
  {"Battlemage","Spell and sword","15% shorter spell cooldowns","Sword  /  Ember supplies x6",
   Weapon::Sword,Spellcraft::Ember,6,0,Trait::Cooldown,-.15f},
  {"Druid","Wild magic","+30% mana regeneration","Bow  /  Mend supplies x8",
   Weapon::Bow,Spellcraft::Mend,8,0,Trait::ManaRegen,.30f}
 };
 inline constexpr Entry Unassigned={"Adventurer","","","",Weapon::Fists,-1,0,0,Trait::None,0.f};
 inline constexpr int Count=sizeof(List)/sizeof(List[0]);
 constexpr bool valid(int id){return id>=0 && id<Count;}
 constexpr const Entry& get(int id){return valid(id)?List[id]:Unassigned;}
 constexpr float bonus(int id,Trait kind)
 {
  const auto& c=get(id);
  return c.trait==kind?c.amount:0.f;
 }
 constexpr float power(int id,int weapon)
 {
  return weapon==int(get(id).weapon)?1.f+bonus(id,Trait::WeaponPower):1.f;
 }
 // Only the confirmation path may issue gear. Restore loads the actual saved
 // inventory, even when the original supplies have all been used.
 inline bool choose(int choice,int& current,bool existing,Spellcraft::Pouch& pouch,
                    int& standardArrows,int& owned,int& selectedSpell)
 {
  if(!valid(choice) || current!=-1)return false;
  const auto& c=get(choice);
  current=choice;
  owned|=1<<int(c.weapon);
  standardArrows=std::min(999,standardArrows+c.arrows);
  for(int herb:Spellcraft::Spells[c.spell].needs)
   if(Spellcraft::valid(herb))
    pouch.count[herb]=std::min(Spellcraft::Capacity,pouch.count[herb]+c.casts);
  if(!existing)selectedSpell=c.spell;
  return true;
 }
}
