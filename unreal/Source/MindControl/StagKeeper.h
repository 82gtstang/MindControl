#pragma once
#include "TownLabels.h"

#include "StagInn.h"
#include "RavenMarket.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

namespace StagInn
{
 // The building is positioned by the centre of its bounds. Recover its
 // authored pivot, including the asymmetric chimney overhang, then test which
 // side has a continuous desk. Door yaw alone cannot distinguish a reflection.
 inline void Locate(UWorld* World,const FVector& Base,const FVector& Entrance,const FVector& BoundsOrigin)
 {
  Origin=Base-FVector(BoundsOrigin.X,BoundsOrigin.Y,0.);
  Front=Entrance;
  Across=FVector(Front.Y,-Front.X,0.);
  const FCollisionQueryParams Query(SCENE_QUERY_STAT(StagInnDesk),true);
  const auto DeskHits=[&](double Sign)
  {
   int32 Hits=0;
   for(double X:{260.,414.,628.})
    if(World->LineTraceTestByChannel(At(Sign*X,406.,195.),At(Sign*X,406.,76.),ECC_Visibility,Query))
     ++Hits;
   return Hits;
  };
  if(DeskHits(1.)>DeskHits(-1.)) Across=-Across;
 }

 inline void OpenDesk(UWorld* World,RavenFair::FacingFn Offset)
 {
  // This role keeps both hands free for conversation and uses the same
  // upright, motionless foot placement as the stationary market staff.
  auto Keeper=MakeShared<RavenFair::FPlayer>();
  Keeper->Spawn(World,Offset,{RavenFair::Costume::Trader,2,181.,1.04},2,false);
  auto* Person=Keeper->Actor.Get();
  if(!Person)
  {
   UE_LOG(LogTemp,Error,TEXT("Stag Inn could not spawn the innkeeper"));
   return;
  }
  Person->Tags.Add(TEXT("StagInnkeeper"));
  TownLabels::Register(Person,TownNames::Keeper,TEXT("Innkeeper"));
  Person->SetCanBeDamaged(false);
  auto* Body=Person->GetSkeletalMeshComponent();
  Body->SetCastShadow(true);
  // Recolour only the brocade panel, leaving the face and metalwork alone.
  for(int32 Slot=0;Slot<Body->GetNumMaterials();++Slot)
   if(auto* Dye=Cast<UMaterialInstanceDynamic>(Body->GetMaterial(Slot)))
    if(Dye!=Keeper->Skin.Get())
     Dye->SetVectorParameterValue(TEXT("ClothDye"),FLinearColor(.082f,4.45f,2.22f));

  const FVector Feet=At(-340.,514.,16.);
  const FVector Facing=Front;
  const auto Update=[World,Keeper,Feet,Facing]()
  {
   auto* PC=World->GetFirstPlayerController();
   const APawn* Player=PC?PC->GetPawn():nullptr;
   FVector Eye=Player?Player->GetActorLocation()-Feet:FVector::ZeroVector;
   // The register hides the standing hero and frames the keeper off centre.
   // Address that camera instead of looking at the empty spot by the desk.
   if(Player && Player->IsHidden() && Eye.SizeSquared()<FMath::Square(450.))
   {
    FVector View;
    FRotator Aim;
    PC->GetPlayerViewPoint(View,Aim);
    Eye=View-Feet;
   }
   const double Clock=World->GetTimeSeconds();
   const double Range=Keeper->Active?2050.:1850.;
   const bool bVisible=Player && Eye.SizeSquared()<Range*Range;
   if(!bVisible && !Keeper->Active && Keeper->Placed) return;
   const double Ahead=FVector::DotProduct(Facing,Eye);
   const double Lateral=Facing.X*Eye.Y-Facing.Y*Eye.X;
   const double Attention=RavenFair::Ease((620.-Eye.Size2D())/300.)*
    RavenFair::Ease(Ahead/145.)*RavenFair::Ease((240.-std::abs(Eye.Z))/90.);
   const double Target=Attention*std::clamp(std::atan2(Lateral,Ahead),-.58,.58);
   Keeper->Look+=(Target-Keeper->Look)*(1.-std::exp(-5.*std::clamp(Clock-Keeper->LastLook,0.,.1)));
   Keeper->LastLook=Clock;
   Keeper->Pose(Feet,Facing.Rotation().Yaw,Clock*.84,0.,0.,bVisible);
  };
  Update();
  FTimerHandle Timer;
  World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Person,Update),1.f/30.f,true);
  ActiveWorld=World;
 }
}
