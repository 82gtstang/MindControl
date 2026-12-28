#pragma once
#include "CryptAbilities.h"
#include "Spellcraft.h"

namespace SkillBook
{
 using Id=CryptSkills::Id;
 using Training=CryptSkills::Training;

 // UI order is independent of the rank array, FBX names and saved slot codes.
 inline constexpr Id Pages[][CryptSkills::Rows+2]={
  {Id::Cleave,Id::Riposte,Id::Flurry,Id::Sword,Id::Thrust,Id::Combo},
  {Id::SplitShot,Id::PiercingShot,Id::ArrowRain,Id::Bow,Id::Aim,Id::Draw},
  {Id::Slide,Id::Roll,Id::Fists,Id::Axe,Id::Spear,Id::Whirlwind,Id::Sweep,Id::Balance},
  {Id::Technique,Id::Critical,Id::Execute,Id::Range,Id::Quiver,Id::Breath},
  {Id::Fire,Id::Storm,Id::Chain,Id::Reach,Id::Focus,Id::Haste},
  {Id::Armor,Id::Dodge,Id::FlameWard,Id::StormWard,Id::Recovery,Id::Siphon}
 };
 inline constexpr int PageCount=sizeof(Pages)/sizeof(*Pages);
 inline constexpr int rows(int page)
 {
  return page<0 || page>=PageCount?0:CryptSkills::Rows+(page==2?2:0);
 }
 inline constexpr int index(int page,int row)
 {
  return page>=0 && page<PageCount && row>=0 && row<rows(page)?int(Pages[page][row]):-1;
 }
 inline constexpr bool complete()
 {
  bool seen[CryptSkills::Count]={};
  for(int page=0;page<PageCount;++page)for(int row=0;row<rows(page);++row)
  {
   const Id id=Pages[page][row];
   if(id==Id::Count || seen[int(id)])return false;
   seen[int(id)]=true;
  }
  for(bool found:seen)if(!found)return false;
  return true;
 }
 static_assert(complete());
 inline constexpr bool isMagic(int skill){return skill>=int(Id::Fire) && skill<=int(Id::Haste);}
 inline constexpr bool applies(Id id,int spell)
 {
  if(!Spellcraft::known(spell))return false;
  switch(id)
  {
   case Id::Fire:return spell==Spellcraft::Ember;
   case Id::Storm:return spell==Spellcraft::Storm || spell==Spellcraft::Tempest;
   case Id::Chain:return spell==Spellcraft::Storm;
   case Id::Reach:return Spellcraft::targeted(spell);
   case Id::Focus:case Id::Haste:return true;
   default:return false;
  }
 }
 inline constexpr int spellFor(int skill)
 {
  return skill==int(Id::Fire)?int(Spellcraft::Ember):
   skill==int(Id::Storm)?int(Spellcraft::Tempest):
   skill==int(Id::Chain)?int(Spellcraft::Storm):-1;
 }
 inline constexpr int recipe(int skill,int selected)
 {
  const int linked=spellFor(skill);
  if(linked>=0)return linked;
  if(Spellcraft::known(selected) && (!isMagic(skill) || applies(Id(skill),selected)))return selected;
  return Spellcraft::Ember;
 }
 inline float mana(const Training& build,int spell)
 {
  return Spellcraft::known(spell)?Spellcraft::Spells[spell].mana*(1.f-build.Fraction(Id::Focus)):0.f;
 }
 inline float baseCooldown(const Training& build){return 1.05f*(1.f-build.Fraction(Id::Haste));}
 // Spellweaving fires after a successful cast, including self casts.
 inline float cooldown(const Training& build)
 {
  float seconds=baseCooldown(build);
  CryptSkills::Trigger(build,Id::Haste,[&](const CryptSkills::Ability& ability){
   if(ability.Kind==CryptSkills::Effect::Recharge)seconds=std::max(0.f,seconds-ability.Amount);
  });
  return seconds;
 }
 inline float range(const Training& build,int spell)
 {
  if(!Spellcraft::targeted(spell))return 0.f;
  return (spell==Spellcraft::Ember?770.f:950.f)*(1.f+build.Fraction(Id::Reach));
 }
 inline float power(const Training& build,int spell)
 {
  if(applies(Id::Fire,spell))return 34.f*(1.f+build.Fraction(Id::Fire));
  if(applies(Id::Storm,spell))return (spell==Spellcraft::Tempest?80.f:28.f)*(1.f+build.Fraction(Id::Storm));
  return spell==Spellcraft::Drain?65.f:0.f;
 }
 inline float chainPower(const Training& build){return 17.f*(1.f+build.Fraction(Id::Chain));}
}
