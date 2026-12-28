#include "SkillAttack.h"
#include "CryptHero.h"
#include "CryptHudLayout.h"
#include "CryptMonster.h"
#include "SkillAnimation.h"
#include "SpellCastVisual.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundBase.h"

void ACryptHero::SetAttackSlot(const SwordSlot::Slot& Slot)
{
 AttackSlot=Slot;
 if(GConfig)
 {
  GConfig->SetInt(TEXT("MindControl.Controls"),TEXT("SkillAttack"),Slot.code(),GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }
}

void ACryptHero::EndSkillDrag(int32 Finger,FVector2D Point)
{
 SkillDrag.move(Finger,Point.X,Point.Y,SkillDragThreshold);
 const auto Gesture=SkillDrag;
 SkillDrag.cancel();
 if(!bInventoryOpen || SkillPage==INDEX_NONE || IsPreviewingSkill() ||
    !GEngine || !GEngine->GameViewport)return;
 FVector2D Size;
 GEngine->GameViewport->GetViewportSize(Size);
 if(Size.X<=0 || Size.Y<=0)return;
 const FCryptHudLayout Layout(Size.X,Size.Y);
 if(Gesture.moving)
 {
  SwordSlot::Slot Selection;
  if(Layout.Hit(Point,Layout.Attack) && Selection.assign(GetTraining(),Gesture.skill,Gesture.tier))
   SetAttackSlot(Selection);
  return;
 }
 if(Gesture.tier==INDEX_NONE)SkillDetail=Gesture.skill;
 else if(IsSkillTrial())PreviewAbility(Gesture.skill,Gesture.tier);
}

// Borrow only the visible prop during a technique. Equipment, relic selection,
// weapon ownership and saved inventory stay on the player's actual loadout.
ECryptWeapon ACryptHero::VisibleWeapon() const
{
 if(MotionSkill==INDEX_NONE)return EquippedWeapon;
 if(SwordSlot::isBow(MotionSkill))return ECryptWeapon::Bow;
 if(SwordSlot::isSword(MotionSkill))return ECryptWeapon::Sword;
 if(MotionSkill==int(CryptSkills::Id::Axe))return ECryptWeapon::Axe;
 if(MotionSkill==int(CryptSkills::Id::Spear))return ECryptWeapon::Spear;
 return ECryptWeapon::Unarmed;
}

void ACryptHero::ShowSkillWeapon(int32 SkillIndex)
{
 const ECryptWeapon Previous=VisibleWeapon();
 MotionSkill=SkillIndex;
 if(Previous!=VisibleWeapon())RefreshHandWeapon(VisibleWeapon());
}

void ACryptHero::StartSkillStrike()
{
 using Skill=CryptSkills::Id;
 if(!AttackSlot.available(GetTraining()) || AttackCooldown>0.f || StrikeDuration>0.f ||
    IsSeated() || bInventoryOpen || bBowAiming || bSwimmingPool || SailingShip.IsValid() ||
    Health<=0.f || ChopTime>0.f || !GetCharacterMovement()->IsMovingOnGround())return;

 const int32 Index=AttackSlot.skill;
 const Skill Id=static_cast<Skill>(Index);
 const bool Bow=SwordSlot::isBow(Index),Magic=SwordSlot::isMagic(Index);
 const float Cost=Magic?14.f*(1.f-Bonus(Skill::Focus)):
   Bow?8.f*(1.f-Bonus(Skill::Breath)):14.f*(1.f-Bonus(Skill::Technique));
 const auto Fail=[this](const TCHAR* Reason){Dialogue=Reason;DialogueTime=1.5f;};
 if(Magic && SpellCooldown>0.f){Fail(TEXT("Spell recovering."));return;}
 if(!IsSkillTrial() && SwordSlot::isSword(Index) && !OwnsWeapon(ECryptWeapon::Sword))
 {Fail(TEXT("Earn the longsword from the Road Patrol quest."));return;}
 if(Bow && !IsSkillTrial() && Arrows[0]<=0){Fail(TEXT("No standard arrows."));return;}
 if((Magic?Mana:Stamina)<Cost){Fail(Magic?TEXT("Not enough mana."):TEXT("Not enough stamina."));return;}
 auto* Clip=FindSkillClip(Index);
 if(!Clip)return;

 const FVector Origin=GetActorLocation();
 const FVector Forward=GetActorForwardVector();
 ACryptMonster* Target=nullptr;
 double Best=FMath::Square(double(SwordSlot::range(Id,GetTraining())));
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  const FVector Delta=It->GetActorLocation()-Origin;
  if(Delta.SizeSquared()>Best || FVector::DotProduct(Forward,Delta.GetSafeNormal())<SwordSlot::aimCosine(Id))continue;
  if(!InSkillRange(*It,Id))continue;
  Target=*It;
  Best=Delta.SizeSquared();
 }
 // Empty-space swings are useful for trying moves out. Never grant a
 // target-dependent benefit, loot or a hit when no enemy was acquired.
 if(Magic){Mana-=Cost;SpellCooldown=SkillAnimation::Duration+.25f;}
 else Stamina-=Cost;
 if(Bow && !IsSkillTrial() && FMath::FRand()>=Bonus(Skill::Quiver))--Arrows[0];
 if(Id==Skill::Riposte)HurtCooldown=FMath::Max(HurtCooldown,SkillAnimation::Contact);
 CancelSwordInput();
 SwordComboStep=0;
 QueuedSwordModes.Reset();
 StrikeTrail.Reset();
 bSpinStrike=bSwordThrust=false;
 StrikeAge=0.f;
 StrikeDuration=SkillAnimation::Duration;
 AttackCooldown=StrikeDuration+.10f;
 VeilTime=0.f;
 SkillStrike.reset();
 SkillStrike.action=AttackSlot;
 SkillVictim=Target;
 GetCharacterMovement()->StopMovementImmediately();
 ConsumeMovementInputVector();
 ShowSkillWeapon(Index);
 PlayOceanAction(Clip,StrikeDuration);
 const FVector Impact=Target?Target->GetActorLocation()+FVector(0,0,22):
   Origin+Forward*(Bow?650.:165.)+FVector(0,0,105.-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 SpellCastVisual::PlaySkill(this,AttackVisuals,Index,AttackSlot.tier,Impact,true);
 if(SwordSlot::isSword(Index) && SwordSound)
  UGameplayStatics::PlaySoundAtLocation(this,SwordSound,Origin,MasterVolume*EffectsVolume);
}

void ACryptHero::UpdateSkillStrike()
{
 if(!IsSeated() && !bSwimmingPool && !SailingShip.IsValid() && Health>0.f &&
    SkillStrike.action.available(GetTraining()))
 {
  while(SkillStrike.takeContact(StrikeAge,SkillAnimation::Contact))ResolveSkillContact();
  if(StrikeAge<StrikeDuration)return;
 }
 StrikeDuration=0.f;
 SkillStrike.reset();
 SkillVictim.Reset();
 ShowSkillWeapon(INDEX_NONE);
}

void ACryptHero::ResolveSkillContact()
{
 using Skill=CryptSkills::Id;
 using Effect=CryptSkills::Effect;
 const int32 Index=SkillStrike.action.skill;
 const Skill Id=static_cast<Skill>(Index);
 const auto& Ability=CryptSkills::Tracks[Index].Tiers[SkillStrike.action.tier];
 const FVector Origin=GetActorLocation();
 const FVector Forward=GetActorForwardVector();
 auto* Target=SkillVictim.Get();
 if(!InSkillRange(Target,Id))Target=nullptr;
 if(Target && FVector::DotProduct(Forward,(Target->GetActorLocation()-Origin).GetSafeNormal())<SwordSlot::aimCosine(Id))
  Target=nullptr;

 const bool Bow=SwordSlot::isBow(Index);
 const bool Magic=SwordSlot::isMagic(Index);
 const ECryptDamage Element=Magic?(Id==Skill::Fire?ECryptDamage::Fire:ECryptDamage::Storm):ECryptDamage::Physical;
 const float Accuracy=GetDexterity()+(Bow?GetTraining().Value(Skill::Aim):0.f);
 float Power=WeaponDamageFor(VisibleWeapon());
 if(Magic)Power=(22.f+(Level-1)*.6f)*(1.f+Bonus(Id==Skill::Fire?Skill::Fire:Skill::Storm));
 if(Id>=Skill::Cleave)Power*=1.f+Bonus(Id);
 Power*=SwordSlot::multiplier(Id);

 // Pick the full set before applying damage. A kill can hide the primary
 // enemy immediately, but the other arrows and the cleave still connect.
 TArray<ACryptMonster*,TInlineAllocator<8>> Targets;
 if(Target)
 {
  Targets.Add(Target);
  if(Id==Skill::Cleave || SwordSlot::isSweep(Id) || Id==Skill::SplitShot ||
     Id==Skill::PiercingShot || Id==Skill::ArrowRain)
  {
   const FVector Center=Target->GetActorLocation();
   const FVector Direction=(Center-Origin).GetSafeNormal();
   for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
   {
    if(*It==Target)continue;
    const FVector Offset=It->GetActorLocation()-Origin;
    const double Along=FVector::DotProduct(Offset,Direction);
    if(!SwordSlot::secondary(Id,Targets.Num(),FVector::DotProduct(Offset.GetSafeNormal(),Forward),
      Along,(Offset-Direction*Along).SizeSquared(),FVector::DistSquared(Center,It->GetActorLocation())))continue;
    if(InSkillRange(*It,Id))Targets.Add(*It);
   }
  }
 }
 ACryptMonster* Hit=nullptr;
 float Dealt=0.f;
 for(ACryptMonster* Foe:Targets)
 {
  const float Before=Foe->GetRemainingHealth();
  if(!Foe->TakeHit(Power,Accuracy,Element))continue;
  if(!Hit)Hit=Foe;
  Dealt+=Before-Foe->GetRemainingHealth();
  if(Foe!=Target && Bow)
   ShowSpell(Origin+FVector(0,0,24),Foe->GetActorLocation(),ECryptDamage::Physical,FLinearColor(1.f,.77f,.32f));
 }

 // Sustain and guards can be used without a victim. On-hit effects require
 // a landed blow. Draw health from actual damage on each Flurry beat.
 if(Ability.Kind==Effect::Drain)
 {
  if(Hit)ApplyAbility(Ability,Hit,Dealt,nullptr);
  return;
 }
 if(SkillStrike.effectUsed)return;
 if(!Hit && (Id<Skill::Armor || Id>Skill::Recovery))return;
 if(Ability.Kind==Effect::Block)PendingBlock=FMath::Max(PendingBlock,Ability.Amount);
 else ApplyAbility(Ability,Hit,Dealt,nullptr);
 SkillStrike.effectUsed=true;
}
