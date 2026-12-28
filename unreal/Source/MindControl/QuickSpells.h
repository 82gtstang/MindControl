#pragma once
#include "Spellcraft.h"

namespace SpellShortcuts
{
 inline constexpr int Count=9, Row=-1, Preview=-2;
 inline constexpr bool slot(int index){return index>=0 && index<Count;}
 inline constexpr bool learned(int spell,int level)
 {
  return Spellcraft::known(spell) && level>=Spellcraft::Spells[spell].level;
 }

 // Bindings overlay the original pockets. Clearing one reveals the original
 // item immediately, without unequipping it or changing inventory counts.
 struct Bar
 {
  int ids[Count];
  Bar(){std::fill_n(ids,Count,-1);}
  int at(int index) const {return slot(index)?ids[index]:-1;}
  int find(int spell) const
  {
   if(Spellcraft::known(spell))for(int i=0;i<Count;++i)if(ids[i]==spell)return i;
   return -1;
  }
  bool bind(int dest,int spell,int level)
  {
   if(!slot(dest) || !learned(spell,level))return false;
   const int from=find(spell);
   if(from>=0)ids[from]=ids[dest];
   ids[dest]=spell;
   return true;
  }
  void clear(int index){if(slot(index))ids[index]=-1;}
  void load(const int* data,int size,int level)
  {
   Bar clean;
   if(data)for(int i=0;i<std::min(size,Count);++i)
    if(learned(data[i],level) && clean.find(data[i])<0)clean.ids[i]=data[i];
   *this=clean;
  }
 };

 struct Gesture
 {
  int finger=-1,source=Row,spell=-1;
  float x=0,y=0;
  bool pending() const {return finger>=0;}
  bool active() const {return pending() && moved;}
  void reset(){*this=Gesture{};}
  void begin(int owner,int origin,int id,float px,float py,float slop)
  {
   if(pending() || owner<0 || !Spellcraft::known(id))return;
   finger=owner;source=origin;spell=id;
   x=startX=px;y=startY=py;threshold=slop;moved=false;
  }
  bool move(int owner,float px,float py)
  {
   if(!pending() || finger!=owner)return false;
   x=px;y=py;
   const float dx=x-startX,dy=y-startY;
   moved=moved || dx*dx+dy*dy>=threshold*threshold;
   return true;
  }
 private:
  float startX=0,startY=0,threshold=0;
  bool moved=false;
 };
}
