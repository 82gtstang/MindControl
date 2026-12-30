#include "CryptHero.h"
#include "TownStables.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"

namespace
{
FVector HorseFeet(const ACryptHero* Hero)
{
 return Hero->GetActorLocation()-FVector(0.,0.,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

// Sweep down with the real player capsule so a sloping landing, not just
// the point below the saddle, has enough room. Never hop through a wall.
bool SaddleLanding(const ACryptHero* Hero,const AActor* Horse,const FVector& Ground,FVector& Out)
{
 const auto* Body=Hero->GetCapsuleComponent();
 const double Half=Body->GetScaledCapsuleHalfHeight();
 const float Radius=Body->GetScaledCapsuleRadius();
 auto* World=Hero->GetWorld();
 FCollisionQueryParams Query(SCENE_QUERY_STAT(SaddleLanding),false,Hero);
 Query.AddIgnoredActor(Horse);
 const auto Shape=FCollisionShape::MakeCapsule(Radius,Body->GetScaledCapsuleHalfHeight());
 const auto Profile=Body->GetCollisionProfileName();
 FHitResult Floor;
 if(!World->SweepSingleByProfile(Floor,Ground+FVector(0,0,Half+52.),Ground+FVector(0,0,Half-56.),
                                 FQuat::Identity,Profile,Shape,Query) ||
    Floor.bStartPenetrating || !Hero->GetCharacterMovement()->IsWalkable(Floor))return false;
 Out=Floor.Location+FVector(0,0,2.);
 if(World->OverlapBlockingTestByProfile(Out,FQuat::Identity,Profile,Shape,Query))return false;
 FHitResult Barrier;
 return !World->SweepSingleByProfile(Barrier,Hero->GetActorLocation(),Out,FQuat::Identity,Profile,
                                     FCollisionShape::MakeSphere(Radius),Query);
}
}

FVector ACryptHero::RiderSeat() const
{
 return FVector(0.,0.,152.-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ACryptHero::HorseMessage(const FString& Message)
{
 Dialogue=Message;
 DialogueTime=4.f;
 AppendEvent(Message);
}

StableTrade::Action ACryptHero::HorseAction() const
{
 using Action=StableTrade::Action;
 if(bCoopProxy || !GetWorld() || Health<=0.f || IsSeated() || bSwimmingPool || IsSailing() ||
    IsClimbingStern() || bBowAiming || IsPreviewingSkill() || StrikeDuration>0.f ||
    bInventoryOpen || bSpellBookOpen || !GetCharacterMovement()->IsMovingOnGround())return Action::None;
 const auto* Horse=PersonalHorse.Get();
 const FVector Gap=Horse?HorseFeet(this)-Horse->GetActorLocation():FVector::ZeroVector;
 return HorseTrade.prompt(TownStables::Nearest(GetActorLocation()),TreasureCount,GetWorld()->GetTimeSeconds(),
                          Horse && StableTrade::inReach(Gap.X,Gap.Y,Gap.Z),bMounted);
}

bool ACryptHero::DeliverHorse(const FVector& At,double Yaw)
{
 if(!GetWorld() || At.ContainsNaN() || !std::isfinite(Yaw) || bMounted)return false;
 // Collection moves the existing animal. A restored save or a remote rider
 // can request the same visual without changing the local purchase contract.
 if(auto* Horse=PersonalHorse.Get())
  return Horse->SetActorLocationAndRotation(At,FRotator(0.,Yaw,0.),false,nullptr,ETeleportType::TeleportPhysics)
         || (Horse->GetActorLocation().Equals(At,.1) && Horse->GetActorRotation().Equals(FRotator(0.,Yaw,0.),.1));
 auto* Horse=RidingHorse::Spawn(GetWorld(),At,Yaw);
 if(!IsValid(Horse))return false;
 if(!bCoopProxy)
 {
  auto* Block=NewObject<UBoxComponent>(Horse);
  Horse->AddInstanceComponent(Block);
  Block->SetupAttachment(Horse->GetRootComponent());
  Block->SetMobility(EComponentMobility::Movable);
  Block->InitBoxExtent(FVector(92.,42.,71.));
  Block->SetRelativeLocation(FVector(-5.,0.,78.));
  Block->SetCanEverAffectNavigation(false);
  Block->SetGenerateOverlapEvents(false);
  Block->SetCollisionProfileName(TEXT("BlockAllDynamic"));
  Block->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
  Block->RegisterComponent();
 }
 PersonalHorse=Horse;
 HorseTravel=0.;
 return true;
}

void ACryptHero::SetRiding(bool bRide)
{
 if(bRide==bMounted || (bRide && !PersonalHorse.IsValid()))return;
 bMounted=bRide;
 HorseTrade.cancel();
 if(auto* Horse=PersonalHorse.Get())
 {
  Horse->SetActorEnableCollision(!bRide && !bCoopProxy);
  if(!bRide)RidingHorse::Pose(Horse,HorseTravel,0.);
 }
 if(bRide)
 {
  PreRideMeshLocation=GetMesh()->GetRelativeLocation();
  FootCamera=CameraBoom->GetRelativeLocation();
  FootArm=CameraBoom->TargetArmLength;
 }
 GetMesh()->SetRelativeLocation(PreRideMeshLocation+FVector(0.,0.,bRide?72.:0.));
 if(bCoopProxy)return;
 CameraBoom->SetRelativeLocation(FootCamera+FVector(0.,0.,bRide?88.:0.));
 CameraBoom->TargetArmLength=FootArm+(bRide?155.f:0.f);
 GetCharacterMovement()->MaxWalkSpeed=bRide?StableTrade::Canter:(SwiftTime>0.f?728.f:520.f);
 TravelView.reset();
}

void ACryptHero::UpdateHorse(float DeltaSeconds)
{
 if(!bCoopProxy && HorseTrade.desk>=0)
  HorseTrade.update(TownStables::Nearest(GetActorLocation()),GetWorld()->GetTimeSeconds());
 if(!bMounted)return;
 auto* Horse=PersonalHorse.Get();
 if(!Horse){SetRiding(false);return;}
 if(!bCoopProxy)
 {
  if(bSwimmingPool || IsSailing() || Health<=0.f){StableHorse();return;}
  GetCharacterMovement()->MaxWalkSpeed=StableTrade::Canter;
 }
 const auto At=HorseFeet(this);
 const double Distance=FVector::Dist2D(At,Horse->GetActorLocation());
 Horse->SetActorLocationAndRotation(At,FRotator(0.,GetActorRotation().Yaw,0.),false,nullptr,ETeleportType::TeleportPhysics);
 // Derive the gait from actual travel, including interpolated co-op motion.
 // A teleport should neither fast-forward the stride nor animate a parked horse.
 const double Advance=DeltaSeconds>0.f && Distance<StableTrade::Canter*DeltaSeconds*2.+10.?Distance:0.;
 HorseTravel+=Advance;
 RidingHorse::Pose(Horse,HorseTravel,Advance>0.?Advance/DeltaSeconds:0.);
}

void ACryptHero::StableHorse()
{
 HorseTrade.cancel();
 if(auto* Horse=PersonalHorse.Get())Horse->Destroy();
 PersonalHorse.Reset();
 SetRiding(false);
 HorseTravel=0.;
}

bool ACryptHero::StepDown()
{
 if(!bMounted || bCoopProxy || !PersonalHorse.IsValid() || !GetCharacterMovement()->IsMovingOnGround())return false;
 UpdateHorse(0.f);
 if(!bMounted)return false;
 const auto Here=HorseFeet(this);
 for(double Offset:{118.,-118.,158.,-158.})
 {
  FVector Landing;
  if(!SaddleLanding(this,PersonalHorse.Get(),Here+GetActorRightVector()*Offset,Landing))continue;
  if(!SetActorLocation(Landing,false,nullptr,ETeleportType::TeleportPhysics))continue;
  GetCharacterMovement()->StopMovementImmediately();
  SetRiding(false);
  return true;
 }
 return false;
}

bool ACryptHero::UseHorse()
{
 using Action=StableTrade::Action;
 const auto Choice=HorseAction();
 if(Choice==Action::None)return false;
 if(Choice==Action::Dismount)
 {
  if(!StepDown())HorseMessage(TEXT("Move to open ground to dismount."));
  return true;
 }
 if(Choice==Action::Mount)
 {
  auto* Horse=PersonalHorse.Get();
  if(!Horse)return false;
  FVector At;
  if(!SaddleLanding(this,Horse,Horse->GetActorLocation(),At))
  {
   HorseMessage(TEXT("Move closer to the saddle on open ground."));
   return true;
  }
  const auto Facing=Horse->GetActorRotation();
  Horse->SetActorEnableCollision(false);
  if(!SetActorLocationAndRotation(At,Facing,false,nullptr,ETeleportType::TeleportPhysics))
  {
   Horse->SetActorEnableCollision(true);
   return true;
  }
  GetCharacterMovement()->StopMovementImmediately();
  if(auto* Pilot=GetController())
  {
   auto View=Pilot->GetControlRotation();
   View.Yaw=Facing.Yaw;
   Pilot->SetControlRotation(View);
  }
  SetRiding(true);
  UpdateHorse(0.f);
  return true;
 }
 const int32 Index=TownStables::Nearest(GetActorLocation());
 if(!TownStables::Valid(Index))return false;
 const double Now=GetWorld()->GetTimeSeconds();
 if(Choice==Action::Short)
 {
  HorseTrade.cancel();
  HorseMessage(TEXT("A riding horse costs 20 gold."));
  return true;
 }
 if(Choice==Action::Offer)
 {
  HorseTrade.offer(Index,Now);
  HorseMessage(TEXT("Buy a horse for 20 gold? Confirm to purchase."));
  return true;
 }
 if(!DeliverHorse(TownStables::Pickup(Index),TownStables::Yaw(Index)))
 {
  HorseMessage(TEXT("Your horse could not be brought out. Try again."));
  return true;
 }
 if(Choice==Action::Confirm && !HorseTrade.accept(Index,TreasureCount,Now,true))
 {
  StableHorse();
  HorseMessage(TEXT("Purchase cancelled. You kept your gold."));
  return true;
 }
 HorseMessage(Choice==Action::Confirm?TEXT("Horse purchased for 20 gold. Mount outside the stable."):
                                     TEXT("Your horse is waiting outside the stable."));
 return true;
}
