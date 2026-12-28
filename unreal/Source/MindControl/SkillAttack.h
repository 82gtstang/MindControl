#pragma once
#include "SwordSlot.h"

namespace SwordSlot
{
 using Skill=CryptSkills::Id;
 inline constexpr bool isBow(int index)
 {
  return (index>=int(Skill::Bow) && index<=int(Skill::Breath)) ||
         (index>=int(Skill::SplitShot) && index<=int(Skill::ArrowRain));
 }
 inline constexpr bool isSword(int index)
 {
  return index==int(Skill::Sword) || (index>=int(Skill::Thrust) && index<=int(Skill::Execute)) ||
         (index>=int(Skill::Cleave) && index<=int(Skill::Flurry));
 }
 inline constexpr bool isMagic(int index)
 {
  return index>=int(Skill::Fire) && index<=int(Skill::Haste);
 }
 inline constexpr bool isSweep(Skill id)
 {
  return id==Skill::Whirlwind || id==Skill::Sweep || id==Skill::Balance;
 }
 inline constexpr float aimCosine(Skill id)
 {
  if(isSweep(id))return -1.f;
  if(id==Skill::Cleave)return .15f;
  if(id==Skill::SplitShot)return .72f;
  if(isBow(int(id)))return .89f;
  return id==Skill::Thrust?.88f:.39f;
 }
 inline float range(Skill id,const CryptSkills::Training& build)
 {
  if(isBow(int(id)))return 2150.f*(1.f+build.Fraction(Skill::Range));
  if(isMagic(int(id)))return 950.f*(1.f+build.Fraction(Skill::Reach));
  if(isSweep(id))return 300.f*(1.f+build.Fraction(Skill::Sweep));
  if(id==Skill::Spear)return 365.f;
  return id==Skill::Cleave?310.f:260.f;
 }
 inline constexpr int beats(Skill id){return id==Skill::Flurry?3:1;}
 inline constexpr float multiplier(Skill id)
 {
  return id==Skill::Flurry?.55f:id==Skill::Riposte?1.35f:id==Skill::ArrowRain?.8f:1.f;
 }
 // Timed contact can span multiple beats on slow frames. Never hit a target
 // twice for one beat, even when the next frame straddles a contact time.
 struct Sequence
 {
  Slot action;
  int next=0;
  bool effectUsed=false;
  bool active() const {return validSkill(action.skill);}
  bool takeContact(float elapsed,float contact)
  {
   if(!active() || next>=beats(Skill(action.skill)) || elapsed<contact+.20f*next)return false;
   ++next;
   return true;
  }
  void reset(){*this=Sequence{};}
 };
 // Secondary targets must also pass the world's visibility and range checks.
 inline bool secondary(Skill id,int count,double facing,double along,double sidewaysSq,double fromAimSq)
 {
  if(isSweep(id) || id==Skill::Cleave)return facing>=aimCosine(id);
  if(id==Skill::SplitShot)return count<3 && facing>=aimCosine(id);
  if(id==Skill::PiercingShot)return along>0 && sidewaysSq<=65.*65.;
  if(id==Skill::ArrowRain)return fromAimSq<=275.*275.;
  return false;
 }
}
