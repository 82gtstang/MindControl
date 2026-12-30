#pragma once
#include "TownLabels.h"
#include "RavenMarket.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

namespace RavenFair
{
 inline void OpenHerbStand(UWorld* World,FacingFn Offset,FVector Threshold,FVector Outside)
 {
  auto Seller=MakeShared<FPlayer>();
  Seller->Spawn(World,Offset,{Costume::Magus,3,174.,1.1},2,false);
  auto* Person=Seller->Actor.Get();
  if(!Person)return;
  Person->Tags.Add(TEXT("TownMerchant"));
  Person->Tags.Add(TEXT("21"));
  Person->Tags.Add(TEXT("ReagentSeller"));
  TownLabels::Register(Person,TownNames::Apothecary,TEXT("Herbalist"));
  Person->SetCanBeDamaged(false);
  Person->GetSkeletalMeshComponent()->SetCastShadow(true);
  const FVector Facing=(Outside-Threshold).GetSafeNormal2D();
  // Leave the full doorway and path clear. Stand under the shop sign.
  const FVector Feet=Threshold+Facing*130.+FVector(-Facing.Y,Facing.X,0.)*164.;
  const auto Update=[World,Seller,Feet,Facing]()
  {
   const auto* Controller=World->GetFirstPlayerController();
   const APawn* Player=Controller?Controller->GetPawn():nullptr;
   const FVector Eye=Player?Player->GetActorLocation()-Feet:FVector::ZeroVector;
   const bool Visible=Player && Eye.SizeSquared()<FMath::Square(Seller->Active?2200.:2000.);
   if(!Visible && !Seller->Active && Seller->Placed)return;
   const double Turn=FMath::FindDeltaAngleDegrees(Facing.Rotation().Yaw,Eye.Rotation().Yaw);
   Seller->Look=FMath::Clamp(Turn*.0174533,-.55,.55)*Ease((600.-Eye.Size2D())/270.);
   Seller->Pose(Feet,Facing.Rotation().Yaw,World->GetTimeSeconds(),0.,0.,Visible);
  };
  Update();
  FTimerHandle Timer;
  World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Person,Update),1.f/25.f,true);
 }
}
