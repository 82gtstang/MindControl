#pragma once
#include <algorithm>
#include <cmath>

// IDs 0 through 9 follow the original medieval herb export. Keep inventory
// IDs stable across saves and append any future species after Wood.
namespace Spellcraft
{
 enum Ingredient : int
 {
  Lavender, Chamomile, Bloodleaf, Mint, Silverleaf, BlueSage, Firebloom,
  Moonflower, LemonBalm, Yarrow, BloodMoss, Garlic, Ginseng, Mandrake,
  Nightshade, Wood, PlantCount
 };
 struct IngredientInfo {const char* name; const char* where; int price;};
 inline constexpr IngredientInfo Plants[]={
  {"Lavender","Look for violet sprigs in open meadows.",0},
  {"Chamomile","White and yellow blooms in fields and the southern valley.",0},
  {"Bloodleaf","Look for deep red leaves in open country.",0},
  {"Mint","Green sprigs grow wild across the mainland.",0},
  {"Silverleaf","Pale leaves catch the light in open fields.",0},
  {"Blue sage","Look for blue flowers on the mainland.",0},
  {"Firebloom","Gather fiery orange blossoms in the wild.",0},
  {"Moonflower","Pale violet blooms grow in open country.",0},
  {"Lemon balm","Look for yellow sprigs in the grasslands.",0},
  {"Yarrow","Small white flowers grow in wild meadows.",0},
  {"Blood moss","Rare. Search marshes and dead trees in Spiritwood.",0},
  {"Garlic","Gather wild bulbs or buy from an apothecary or sorcerer.",2},
  {"Ginseng","Find wild roots or buy from the sorcerer or apothecary.",3},
  {"Mandrake root","Midnight only. Fens of the Dead and Bloody Plains, beyond the gate.",0},
  {"Nightshade","Midnight only. Poisonous caps in Spiritwood and the marshes.",0},
  {"Wood","Chop a tree. Burn one wood outdoors to wait until midnight.",0}
 };
 enum Art : int { Ember, Mend, Refresh, Ward, Purify, Haste, Storm, Venom, Veil, Drain, Restore, Tempest, SpellCount };
 struct Entry {const char* name;const char* effect;int level,mana;int needs[3];};
 inline constexpr Entry Spells[]={
  {"Ember","Hurl fire at one enemy for 34 base damage.",1,19,{Firebloom,-1,-1}},
  {"Mend","Restore 30 health.",1,10,{Chamomile,-1,-1}},
  {"Second wind","Restore 60 stamina.",1,9,{Mint,LemonBalm,-1}},
  {"Garlic ward","Reduce incoming damage by 40% for 45 seconds.",2,14,{Garlic,Silverleaf,-1}},
  {"Purify","Heal 55 HP and block poison for 45 seconds.",3,18,{Garlic,Ginseng,-1}},
  {"Fleetfoot","Move 40% faster and gain 10 dexterity for 60 seconds.",3,20,{BloodMoss,Lavender,-1}},
  {"Chain storm","Strike for 28 base damage. Chain to a second foe for 17.",4,28,{BlueSage,Moonflower,-1}},
  {"Venom","Poison a foe for 8 seconds and weaken its armor.",5,24,{Nightshade,Bloodleaf,-1}},
  {"Veil of dusk","Hide from enemies for 15 seconds or until you attack.",6,26,{Nightshade,Silverleaf,-1}},
  {"Shadow drain","Deal 65 base damage and heal half the damage dealt.",7,36,{Nightshade,Mandrake,Bloodleaf}},
  {"Restoration","Restore all health and stamina. Block poison for 90 seconds.",8,42,{Mandrake,Garlic,Ginseng}},
  {"Tempest","Strike nearby visible foes with lightning and root them for 5 seconds.",10,58,{Mandrake,BloodMoss,Yarrow}}
 };
 static_assert(sizeof(Plants)/sizeof(*Plants)==PlantCount && sizeof(Spells)/sizeof(*Spells)==SpellCount);
 inline constexpr int Capacity=999;
 constexpr bool valid(int i){return i>=0 && i<PlantCount;}
 constexpr bool known(int i){return i>=0 && i<SpellCount;}
 constexpr bool nocturnal(int i){return i==Mandrake || i==Nightshade;}
 constexpr int xp(int i){return i==Wood?5:(nocturnal(i)||i==BloodMoss?8:3);}
 constexpr int regrow(int i){return nocturnal(i)?1440:(i==Wood || i==BloodMoss?480:240);}
 constexpr bool targeted(int i){return i==Ember || i==Storm || i==Venom || i==Drain || i==Tempest;}

 // One real second advances the field clock one game minute. Store absolute
 // time so a wait at camp can also mature harvested patches across midnight.
 inline constexpr int Day=1440;
 struct Pouch
 {
  int count[PlantCount]={};
  double minutes=9.*60.;
  int minute() const {return int(std::fmod(minutes,double(Day)));}
  bool midnight() const {return minute()<60;}
  bool canGather(int i) const
  {
   return valid(i) && count[i]<Capacity && (!nocturnal(i)||midnight());
  }
  bool buy(int i,int& coins)
  {
   if(!valid(i) || !Plants[i].price || count[i]>=Capacity || coins<Plants[i].price) return false;
   coins-=Plants[i].price;
   ++count[i];
   return true;
  }
  bool camp()
  {
   if(count[Wood]<1 || midnight())return false;
   --count[Wood];
   minutes=(std::floor(minutes/Day)+1.)*Day;
   return true;
  }
  int missing(int spell) const
  {
   if(known(spell))
    for(int n:Spells[spell].needs)if(valid(n) && count[n]<1)return n;
   return -1;
  }
  bool spend(int spell,int level,float cost,float& mana)
  {
   if(!known(spell) || level<Spells[spell].level || !std::isfinite(cost) || cost<=0.f ||
      !(mana>=cost) || missing(spell)!=-1)return false;
   for(int n:Spells[spell].needs)if(valid(n))--count[n];
   mana-=cost;
   return true;
  }
  void load(const int* data,int size,double clock)
  {
   for(int i=0;i<PlantCount;++i)count[i]=data&&i<size ? std::clamp(data[i],0,Capacity) : 0;
   minutes=std::isfinite(clock) && clock>=0. && clock<1.e10?clock:540.;
  }
 };
}
