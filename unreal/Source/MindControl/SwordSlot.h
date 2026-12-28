#pragma once
#include "SkillBook.h"
#include <cmath>

namespace SwordSlot
{
 inline constexpr int TierCount=sizeof(CryptSkills::Gates)/sizeof(*CryptSkills::Gates);
 inline constexpr bool validSkill(int index){return index>=0 && index<CryptSkills::Count && !SkillBook::isMagic(index);}
 inline constexpr bool validTier(int index){return index>=0 && index<TierCount;}

 struct Slot
 {
  int skill=-1,tier=-1;

  bool available(const CryptSkills::Training& build) const
  {
   return validSkill(skill) && validTier(tier) && build.Ranks[skill]>=CryptSkills::Gates[tier];
  }

  // Revalidate at drop time. Row drags select the highest unlocked tier,
  // while an explicit tier remains pinned across later rank increases.
  bool assign(const CryptSkills::Training& build,int index,int tierIndex)
  {
   if(!validSkill(index))return false;
   Slot next{index,tierIndex};
   if(tierIndex==-1)
   {
    for(int i=0;i<TierCount && build.Ranks[index]>=CryptSkills::Gates[i];++i)next.tier=i;
   }
   if(!next.available(build))return false;
   *this=next;
   return true;
  }

  void clear(){*this=Slot{};}
  int code() const {return validSkill(skill) && validTier(tier)?1+skill*TierCount+tier:0;}
  void restore(const CryptSkills::Training& build,int encoded)
  {
   clear();
   if(encoded>0 && encoded<=CryptSkills::Count*TierCount)
    assign(build,(encoded-1)/TierCount,(encoded-1)%TierCount);
  }
 };

 struct Drag
 {
  int finger=-1,skill=-1,tier=-1;
  bool moving=false;
  float x=0,y=0;

  bool begin(int fingerId,int index,int tierIndex,float px,float py)
  {
   if(finger>=0 || fingerId<0 || !validSkill(index) || (tierIndex!=-1 && !validTier(tierIndex))
      || !std::isfinite(px) || !std::isfinite(py))return false;
   finger=fingerId;skill=index;tier=tierIndex;
   x=startX=px;y=startY=py;moving=false;
   return true;
  }

  void move(int fingerId,float px,float py,float threshold)
  {
   if(finger<0 || fingerId!=finger || !std::isfinite(px) || !std::isfinite(py)
      || !std::isfinite(threshold) || threshold<=0)return;
   x=px;y=py;
   const double dx=double(x)-startX,dy=double(y)-startY;
   moving=moving || dx*dx+dy*dy>=double(threshold)*threshold;
  }
  void cancel(){*this=Drag{};}
 private:
  float startX=0,startY=0;
 };
}
