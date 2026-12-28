#pragma once

// Stable save order. Append new IDs rather than reordering existing ranks.
namespace CryptSkills
{
 enum class Id
 {
  Fists, Sword, Axe, Spear, Thrust, Combo,
  Whirlwind, Sweep, Balance, Technique, Critical, Execute,
  Bow, Aim, Range, Draw, Quiver, Breath,
  Fire, Storm, Chain, Reach, Focus, Haste,
  Armor, Dodge, FlameWard, StormWard, Recovery, Siphon,
  Cleave, Riposte, Flurry, SplitShot, PiercingShot, ArrowRain,
  Slide, Roll, Count
 };
 inline constexpr int MaxLevel=99, MaxRank=50, PerLevel=3, Rows=6;
 inline constexpr int Count=static_cast<int>(Id::Count);
 inline constexpr const char* Schools[]={"Sword","Bow","Melee","Tactics","Magic","Defense"};
 struct Entry { const char* Name; const char* Effect; float Step; };
 // Step is the displayed and applied bonus per rank, in percentage points
 // unless the effect explicitly names a flat quantity.
 inline constexpr Entry Book[]={
  {"Iron Fists","Unarmed damage",1.f},{"Swordcraft","Sword damage",.8f},
  {"Axe Mastery","Axe damage",.8f},{"Pike Training","Spear damage",.8f},
  {"Lunge","Thrust damage",.7f},{"Momentum","Sword damage per combo step after first",.4f},
  {"Whirlwind","Spin damage",.8f},{"Wide Sweep","Spin radius",.5f},
  {"Balance","Spin stamina saved",.8f},{"Technique","Melee stamina saved",.6f},
  {"Keen Edge","Chance of 1.5x melee damage",.5f},{"Finisher","Melee damage below 30% enemy HP",1.f},
  {"Archery","Bow damage",.8f},{"Steady Aim","Bow accuracy (dexterity)",.4f},
  {"Longshot","Arrow range",1.f},{"Quick Draw","Bow cooldown reduction",.6f},
  {"Fletcher","Chance to keep an arrow",.8f},{"Slow Breath","Bow stamina saved",.8f},
  {"Ember","Fire spell damage",1.f},{"Tempest","Storm spell damage",1.f},
  {"Forked Bolt","Chained lightning damage",1.5f},{"Far Casting","Spell targeting range",.8f},
  {"Focus","Spell mana saved",.7f},{"Spellweaving","Spell cooldown reduction",.7f},
  {"Iron Guard","Armor rating",.4f},{"Sidestep","Chance to evade a landed hit",.4f},
  {"Fire Ward","Fire damage resisted",1.f},{"Storm Ward","Storm damage resisted",1.f},
  {"Mending","Health regeneration",2.f},{"Life Harvest","HP restored per kill",.3f},
  {"Cleave","Cleave damage",.6f},{"Riposte","Riposte damage",.6f},
  {"Flurry","Flurry damage",.6f},{"Split Shot","Split Shot damage",.6f},
  {"Piercing Shot","Piercing Shot damage",.6f},{"Arrow Rain","Arrow Rain damage",.6f},
  {"Slide","Slide stamina saved",.5f},{"Roll","Roll stamina saved",.5f}
 };
 static_assert(Count==38 && sizeof(Book)/sizeof(Book[0])==Count && sizeof(Schools)/sizeof(Schools[0])==6);
 constexpr int Need(int level) { return 30+(level-1)*3/8; }
 inline void Award(int& level,int& xp,int gain)
 {
  if(gain<=0 || level>=MaxLevel) return;
  while(level<MaxLevel && gain>=Need(level)-xp)
  {
   gain-=Need(level)-xp;
   xp=0;
   ++level;
  }
  if(level<MaxLevel) xp+=gain;
 }
 inline void RestoreLevel(int& level,int& xp,int saved,int progress,bool legacy)
 {
  level=saved<1?1:saved>MaxLevel?MaxLevel:saved;
  const int limit=legacy?100+(level-1)*40:Need(level);
  xp=progress<0?0:progress>=limit?limit-1:progress;
  if(level==MaxLevel) { xp=0; return; }
  if(legacy)
  {
   int total=xp;
   for(int i=1;i<level;++i) total+=100+(i-1)*40;
   level=1;
   xp=0;
   Award(level,xp,total);
  }
 }
 struct Training
 {
  int Ranks[Count]={};
  int Available(int level) const
  {
   int points=(level-1)*PerLevel;
   for(int rank:Ranks) points-=rank;
   return points;
  }
  bool Change(int level,int index,int delta)
  {
   if(index<0 || index>=Count || (delta!=1 && delta!=-1)) return false;
   if(delta>0 && (Ranks[index]>=MaxRank || Available(level)<=0)) return false;
   if(delta<0 && !Ranks[index]) return false;
   Ranks[index]+=delta;
   return true;
  }
  void Restore(int level,const int* values,int size)
  {
   int left=(level-1)*PerLevel;
   for(int i=0;i<Count;++i)
   {
    int n=i<size?values[i]:0;
    n=n<0?0:n>MaxRank?MaxRank:n;
    Ranks[i]=n>left?left:n;
    left-=Ranks[i];
   }
  }
  float Value(Id id) const
  {
   const int i=static_cast<int>(id);
   return Book[i].Step*Ranks[i];
  }
  float Fraction(Id id) const { return Value(id)*.01f; }
 };

 // The trial is a read-only view. Saves, refunds and point budgets always
 // belong to the earned build, even during a level-up or an autosave.
 inline const Training& Effective(const Training& earned,bool trial)
 {
  static constexpr Training all=[](){
   Training result;
   for(int& rank:result.Ranks) rank=MaxRank;
   return result;
  }();
  return trial?all:earned;
 }
}
