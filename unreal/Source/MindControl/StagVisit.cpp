#include "CryptHero.h"
#include "StagInn.h"
#include "CryptHeroAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

const TCHAR* ACryptHero::RoomName(int32 Number)
{
 static const TCHAR* Names[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV"),TEXT("V")};
 static_assert(UE_ARRAY_COUNT(Names)==StagStay::Rooms);
 return StagStay::valid(Number)?Names[Number]:TEXT("");
}

int32 ACryptHero::InnTarget() const
{
 if(!StagInn::Ready(GetWorld()) || Health<=0.f || bSwimmingPool || SailingShip.IsValid() ||
    bInventoryOpen || bWatchingStage || bPokerOpen || StrikeDuration>0.f ||
    (!Inn.busy() && !GetCharacterMovement()->IsMovingOnGround())) return StagStay::Away;
 const FVector Here=StagInn::Local(GetActorLocation());
 return StagStay::target(Here.X,Here.Y,Here.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

bool ACryptHero::InteractAtInn()
{
 const int32 Where=InnTarget();
 if(Where==StagStay::Away) return false;
 if(Inn.open(Where) || Inn.sleep(Where))
 {
  BeginInnVisit();
  return true;
 }
 if(!Inn.booked())
  Dialogue=TEXT("You need a room key. Visit the innkeeper at the counter downstairs.");
 else if(Where==StagStay::Desk)
  Dialogue=FString::Printf(TEXT("Your key is for room %s. Follow the upstairs runner and look for the number above the door."),RoomName(Inn.key));
 else
  Dialogue=FString::Printf(TEXT("This is room %s. Your key is for room %s."),RoomName(Where),RoomName(Inn.key));
 DialogueTime=4.f;
 return true;
}

void ACryptHero::PreviousRoom()
{
 if(Inn.desk()) Inn.selected=(Inn.selected+StagStay::Rooms-1)%StagStay::Rooms;
}
void ACryptHero::NextRoom()
{
 if(Inn.desk()) Inn.selected=(Inn.selected+1)%StagStay::Rooms;
}
void ACryptHero::LeaveDesk()
{
 if(!Inn.desk()) return;
 Inn.cancel();
 EndInnVisit();
}
void ACryptHero::ConfirmRoom()
{
 if(!Inn.desk())return;
 const int32 AtDesk=InnTarget();
 if(AtDesk!=StagStay::Desk){LeaveDesk();return;}
 if(!Inn.rent(AtDesk,TreasureCount))return;
 EndInnVisit();
 Dialogue=FString::Printf(TEXT("Here's your key. Room %s is upstairs. Use Interact at the foot of the bed to sleep."),RoomName(Inn.key));
 DialogueTime=6.f;
 AppendEvent(FString::Printf(TEXT("Stag Inn  |  Room %s rented for %d treasure."),RoomName(Inn.key),StagStay::Price));
 SaveProgress();
}

void ACryptHero::SetRestGearHidden(bool bHide)
{
 for(UStaticMeshComponent* Part:{SwordVisual,WeaponHead,WeaponGrip,BowVisual,QuiverVisual,ArmorVisual})
  if(Part) Part->SetHiddenInGame(bHide);
 if(SwordBlade) SwordBlade->SetHiddenInGame(bHide);
 UpdateTorch();
}

void ACryptHero::BeginInnVisit()
{
 EndBowAim(false);
 CancelSwordInput();
 MoveAxes=FVector2D::ZeroVector;
 ThumbFinger=INDEX_NONE;
 ConsumeMovementInputVector();
 GetCharacterMovement()->StopMovementImmediately();
 GetCharacterMovement()->DisableMovement();
 if(auto* PC=Cast<APlayerController>(GetController()))
 {
  PC->FlushPressedKeys();
  PC->SetVirtualJoystickVisibility(false);
 }
 Dialogue.Reset();
 DialogueTime=0.f;
 bInnWasHidden=IsHidden();
 StandingMesh=GetMesh()->GetRelativeTransform();
 if(Inn.desk()) SetActorHiddenInGame(true);
 SetRestGearHidden(true);
}

void ACryptHero::EndInnVisit()
{
 SetActorHiddenInGame(bInnWasHidden);
 SetRestGearHidden(false);
 MoveAxes=FVector2D::ZeroVector;
 ConsumeMovementInputVector();
 GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 if(auto* PC=Cast<APlayerController>(GetController()))
 {
  PC->FlushPressedKeys();
  PC->SetVirtualJoystickVisibility(true);
 }
}

void ACryptHero::SetLyingDown(bool bInBed)
{
 // The capsule stays on the rug. Only the visible body lies on the mattress,
 // so no collision bypass or teleport is needed on wake or interruption.
 if(bInBed)
 {
  // Settle on the pillow beside the bedside lamp, clear of the posts.
  const double Offset=Inn.key%2 ? 22. : -22.;
  const FVector Center=StagInn::At(StagStay::bedX(Inn.key)+Offset,432.,426.);
  const FQuat Supine=FRotator(90.,StagInn::Front.Rotation().Yaw,0.).Quaternion();
  GetMesh()->SetWorldLocationAndRotation(Center+Supine.RotateVector(StandingMesh.GetLocation()),
   Supine*StandingMesh.GetRotation(),false,nullptr,ETeleportType::TeleportPhysics);
 }
 else GetMesh()->SetRelativeTransform(StandingMesh,false,nullptr,ETeleportType::TeleportPhysics);
 UAnimSequence* Clip=OceanIdle;
 if(bInBed && OceanSleep && GetMesh()->GetSkeletalMeshAsset() &&
    OceanSleep->GetSkeleton()==GetMesh()->GetSkeletalMeshAsset()->GetSkeleton()) Clip=OceanSleep;
 if(Clip)
 {
  ActiveOceanAnimation=Clip;
  OceanActionTime=0.f;
  StartOceanClip(Clip,true,0.f,0.f);
 }
}

void ACryptHero::TickInn(float DeltaSeconds)
{
 if(auto* Anim=Cast<UCryptHeroAnimInstance>(GetMesh()->GetAnimInstance())) Anim->Advance(DeltaSeconds);
 const bool bWasInBed=Inn.inBed();
 const bool bDone=Inn.advance(DeltaSeconds,Health,Stamina);
 if(bWasInBed!=Inn.inBed()) SetLyingDown(Inn.inBed());
 if(!bDone)return;
 EndInnVisit();
 RecoveryDelay=0.f;
 Dialogue=TEXT("You wake well rested. Health and stamina are full.");
 DialogueTime=4.f;
 AppendEvent(Dialogue);
 SaveProgress();
}

void ACryptHero::InnCamera(FMinimalViewInfo& View) const
{
 int32 Width=0,Height=0;
 if(auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(Width,Height);
 if(Width<=0 || Height<=0){Width=1600;Height=900;}
 const float Aspect=float(Width)/Height;
 View.AspectRatio=Aspect;
 View.bConstrainAspectRatio=true;
 FVector Aim;
 float HalfWidth;
 if(Inn.desk())
 {
  // Keep the speaker in the uncovered portion of the screen on a tablet
  // as well as on a wide phone. The desk and register remain visible.
  const StagStay::Ledger Page(Width,Height);
  HalfWidth=.41f*FMath::Max(1.12f,Aspect);
  const FVector Right=(-StagInn::Front).Rotation().Quaternion().GetRightVector();
  const FVector Shift=Right*((1.-Page.x/Width)*HalfWidth*179.);
  View.Location=StagInn::At(-340.,339.,184.)+Shift;
  Aim=StagInn::At(-340.,514.,148.)+Shift;
 }
 else
 {
  const double X=StagStay::bedX(Inn.key);
  const double Side=Inn.key%2 ? 1. : -1.;
  View.Location=StagInn::At(X+Side*(62.-3.*Inn.elapsed),224.+3.*Inn.elapsed,547.);
  Aim=StagInn::At(X,411.,422.);
  HalfWidth=FMath::Max(.62f,.406f*Aspect);
 }
 View.Rotation=(Aim-View.Location).Rotation();
 View.FOV=FMath::RadiansToDegrees(2.f*FMath::Atan(HalfWidth));
}
