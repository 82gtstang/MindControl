#include "SkillAttack.h"
#include "CryptHero.h"
#include "CryptHudLayout.h"
#include "CryptMonster.h"
#include "TownCombat.h"
#include "SkillAnimation.h"
#include "SpellCastVisual.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Curves/CurveFloat.h"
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
  if(Layout.Hit(Point,Layout.Skill) && Selection.assign(GetTraining(),Gesture.skill,Gesture.tier))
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

// Keep the capsule under CharacterMovement so blocking surfaces, slopes
// and steps use the same collision rules as ordinary ground movement.
void ACryptHero::BeginSkillTravel(CryptSkills::Id Id)
{
 const FVector Camera=FRotator(0,TravelView.basis(GetControlRotation().Yaw),0).Vector();
 const FVector Facing=GetActorForwardVector();
 const FVector Velocity=GetVelocity();
 const auto XY=MeleeMovement::direction(MoveAxes.X,MoveAxes.Y,{Camera.X,Camera.Y},
   {Velocity.X,Velocity.Y},{Facing.X,Facing.Y});
 const FVector Direction(XY.x,XY.y,0.);
 SetActorRotation(Direction.Rotation());
 const auto Travel=MeleeMovement::motion(Id);
 if(!SkillTravelCurve)SkillTravelCurve=NewObject<UCurveFloat>(this);
 auto& Curve=SkillTravelCurve->FloatCurve;
 Curve.Reset();
 const auto Key=[&Curve](float Time,float Value)
 {
  const auto Handle=Curve.AddKey(Time,Value);
  Curve.SetKeyInterpMode(Handle,RCIM_Linear);
 };
 Key(0.f,0.f);Key(Travel.start,0.f);Key(Travel.peak,1.f);
 Key(Travel.brake,1.f);Key(Travel.end,0.f);Key(1.f,0.f);
 auto Source=MakeShared<FRootMotionSource_ConstantForce>();
 Source->InstanceName=TEXT("MeleeTravel");
 Source->Priority=500;
 Source->AccumulateMode=ERootMotionAccumulateMode::Override;
 Source->bInLocalSpace=false;
 Source->Duration=Travel.duration;
 Source->StrengthOverTime=SkillTravelCurve;
 Source->Force=Direction*Travel.speed();
 GetCharacterMovement()->StopMovementImmediately();
 GetCharacterMovement()->ApplyRootMotionSource(Source);
}

void ACryptHero::ResetSkillStrike()
{
 if(MeleeMovement::isMove(SkillStrike.action.skill))
 {
  GetCharacterMovement()->RemoveRootMotionSource(TEXT("MeleeTravel"));
  OceanActionTime=0.f;
 }
 SkillStrike.reset();
 SkillVictim.Reset();
 if(!IsPreviewingSkill())ShowSkillWeapon(INDEX_NONE);
}

void ACryptHero::StartSkillStrike()
{
 if(IsRiding())return;
 using Skill=CryptSkills::Id;
 if(!AttackSlot.available(GetTraining()) || AttackCooldown>0.f || StrikeDuration>0.f ||
    IsSeated() || bInventoryOpen || bBowAiming || bSwimmingPool || SailingShip.IsValid() ||
    Health<=0.f || ChopTime>0.f || !GetCharacterMovement()->IsMovingOnGround())return;

 const int32 Index=AttackSlot.skill;
 const Skill Id=static_cast<Skill>(Index);
 const bool Bow=SwordSlot::isBow(Index);
 const bool Travel=MeleeMovement::isMove(Index);
 const float Cost=Travel?MeleeMovement::motion(Id).cost*(1.f-Bonus(Id)):
   Bow?8.f*(1.f-Bonus(Skill::Breath)):14.f*(1.f-Bonus(Skill::Technique));
 const auto Fail=[this](const TCHAR* Reason){Dialogue=Reason;DialogueTime=1.5f;};
 if(!IsSkillTrial() && SwordSlot::isSword(Index) && !OwnsWeapon(ECryptWeapon::Sword))
 {Fail(TEXT("Earn the longsword from the Road Patrol quest."));return;}
 if(Bow && !IsSkillTrial() && Arrows[0]<=0){Fail(TEXT("No standard arrows."));return;}
 if(Stamina<Cost){Fail(TEXT("Not enough stamina."));return;}
 auto* Clip=FindSkillClip(Index);
 if(!Clip)return;

 const FVector Origin=GetActorLocation();
 const FVector Forward=GetActorForwardVector();
 ACryptMonster* Target=nullptr;
 double Best=FMath::Square(double(SwordSlot::range(Id,GetTraining())));
 if(!Travel)for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  const FVector Delta=It->GetActorLocation()-Origin;
  if(Delta.SizeSquared()>Best || FVector::DotProduct(Forward,Delta.GetSafeNormal())<SwordSlot::aimCosine(Id))continue;
  if(!InSkillRange(*It,Id))continue;
  Target=*It;
  Best=Delta.SizeSquared();
 }
 // Empty-space swings are useful for trying moves out. Never grant a
 // target-dependent benefit, loot or a hit when no enemy was acquired.
 Stamina-=Cost;
 if(Bow && !IsSkillTrial() && FMath::FRand()>=Bonus(Skill::Quiver))--Arrows[0];
 if(Id==Skill::Riposte)HurtCooldown=FMath::Max(HurtCooldown,SkillAnimation::Contact);
 CancelSwordInput();
 SwordComboStep=0;
 QueuedSwordModes.Reset();
 StrikeTrail.Reset();
 bSpinStrike=bSwordThrust=false;
 StrikeAge=0.f;
 StrikeDuration=Travel?MeleeMovement::motion(Id).duration:SkillAnimation::Duration;
 AttackCooldown=StrikeDuration+.10f;
 StopSneaking();
 VeilTime=0.f;
 SkillStrike.reset();
 SkillStrike.action=AttackSlot;
 SkillVictim=Target;
 if(Travel)
 {
  BeginSkillTravel(Id);
  ApplyAbility(CryptSkills::Tracks[Index].Tiers[AttackSlot.tier],nullptr,0.f,nullptr);
  SkillStrike.effectUsed=true;
 }
 else GetCharacterMovement()->StopMovementImmediately();
 ConsumeMovementInputVector();
 ShowSkillWeapon(Index);
 PlayOceanAction(Clip,StrikeDuration);
 const FVector Impact=Target?Target->GetActorLocation()+FVector(0,0,22):
   Origin+Forward*(Bow?650.:165.)+FVector(0,0,105.-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 SpellCastVisual::PlaySkill(this,AttackVisuals,Index,AttackSlot.tier,Impact,true,SkillAnimation::Duration/StrikeDuration);
 if(SwordSlot::isSword(Index) && SwordSound)
  UGameplayStatics::PlaySoundAtLocation(this,SwordSound,Origin,MasterVolume*EffectsVolume);
}

void ACryptHero::UpdateSkillStrike()
{
 const bool Travel=MeleeMovement::isMove(SkillStrike.action.skill);
 if(!IsSeated() && !bSwimmingPool && !SailingShip.IsValid() && Health>0.f &&
    (!Travel || GetCharacterMovement()->IsMovingOnGround()) && SkillStrike.action.available(GetTraining()))
 {
  while(SkillStrike.takeContact(StrikeAge,SkillAnimation::Contact))ResolveSkillContact();
  if(StrikeAge<StrikeDuration)return;
 }
 StrikeDuration=0.f;
 ResetSkillStrike();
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
 const float Accuracy=GetDexterity()+(Bow?GetTraining().Value(Skill::Aim):0.f);
 float Power=WeaponDamageFor(VisibleWeapon());
 if(Id>=Skill::Cleave)Power*=1.f+Bonus(Id);
 Power*=SwordSlot::multiplier(Id);
 // takeContact has already advanced this beat. Never call from animation
 // previews or apply an attack to bystanders for a defensive technique.
 if(!Target && !SkillVictim.IsValid() && !bGuestSession && !bLeaving && (Id<Skill::Armor || Id>=Skill::Cleave))
 {
  const double Reach=SwordSlot::range(Id,GetTraining());
  if(Bow)
  {
   const FVector Start=Origin+FVector(0,0,26);
   FVector Impact=Start;
   if(AActor* Resident=TownCombat::ArrowTarget(this,Start,Start+Forward*Reach,Impact))
    TownCombat::Hurt(this,Resident,Power,ECryptDamage::Physical);
  }
  else
   TownCombat::Strike(this,Origin,Forward,Reach,SwordSlot::aimCosine(Id),Power,ECryptDamage::Physical,
                      Id==Skill::Cleave || SwordSlot::isSweep(Id));
 }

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
  if(!Foe->TakeHit(Power,Accuracy,ECryptDamage::Physical))continue;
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
