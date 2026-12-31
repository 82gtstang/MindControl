#pragma once
#include "TownLabels.h"
#include "RavenBody.h"
#include "RavenFootTraffic.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace RavenFair
{
struct FStreetWalker
{
 TWeakObjectPtr<ASkeletalMeshActor> Actor;
 FBodyFit Fit;
 double Yaw=0.,Cycle=0.;
 bool Visible=false;

 void Spawn(UWorld* World,int32 Index,const RavenPlan::Walker& W)
 {
  const FString Id=FString::Printf(TEXT("W%02d"),Index+1);
  const FString Folder=FString::Printf(TEXT("/Game/Characters/Town/Walkers/%s/"),*Id);
  auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*(Folder+Id+TEXT(".")+Id));
  auto* Walk=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Walk.Walk")));
  if(!Mesh || !Walk || Walk->GetPlayLength()<=0.f || W.route.size()<2)
  {
   UE_LOG(LogTemp,Error,TEXT("Missing Ravenshollow rig, walk or route for %s"),*Id);
   return;
  }
  auto* Person=World->SpawnActor<ASkeletalMeshActor>(FVector(W.at.x,W.at.y,0.),FRotator::ZeroRotator);
  if(!Person) return;
  const bool Watch=Index<RavenPlan::PatrolCount;
  Fit.Measure(Mesh,Watch?176.+(Index*5)%7:163.+(Index*7)%17);
  Actor=Person;
  Person->Tags.Add(Watch?TEXT("TownPatrol"):TEXT("TownWalker"));
  Person->Tags.Add(FName(*Id));
  static_assert(RavenPlan::WalkerCount==UE_ARRAY_COUNT(TownNames::Streets));
  TownLabels::Register(Person,TownNames::Streets[Index],Watch?TEXT("Guard"):nullptr);
  Person->Tags.AddUnique(TEXT("TownManagedVisibility"));
  Person->SetActorHiddenInGame(true);
  auto* Body=Person->GetSkeletalMeshComponent();
  Body->SetMobility(EComponentMobility::Movable);
  Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Body->SetCanEverAffectNavigation(false);
  Body->SetCastShadow(false);
  Body->SetSkeletalMesh(Mesh);
  Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
  Person->SetActorScale3D(FVector(Fit.Scale));
  Yaw=FMath::RadiansToDegrees(std::atan2(W.forward.y,W.forward.x));
  Cycle=Walk->GetPlayLength();
  Body->PlayAnimation(Walk,true);
  Body->SetPlayRate(0.f);
  Body->SetComponentTickEnabled(false);
 }
 void Show(const RavenPlan::Walker& W,int32 Index,FVector Eye,double PavingZ,double Dt)
 {
  if(!Actor.IsValid()) return;
  FVector Feet(W.at.x,W.at.y,PavingZ);
  double Heading=FMath::RadiansToDegrees(std::atan2(W.forward.y,W.forward.x));
  double Phase=std::fmod(Index*.381966+W.walked/(126.5*Fit.Scale),1.);
  double Weight=0.;
  TownCombat::Pose(Actor.Get(),Feet,Heading,Phase,Weight);
  const bool Nearby=!TownCombat::Down(Actor.Get()) && FVector::DistSquared(Eye,Feet)<FMath::Square(Visible?4850.:4550.);
  if(!Visible && !Nearby) return;
  auto* Body=Actor->GetSkeletalMeshComponent();
  if(Visible!=Nearby)
  {
   Body->SetComponentTickEnabled(Nearby);
   Actor->SetActorHiddenInGame(!Nearby);
   Visible=Nearby;
   if(!Nearby) return;
   Yaw=FMath::RadiansToDegrees(std::atan2(W.forward.y,W.forward.x));
  }
  Yaw+=std::clamp(std::remainder(Heading-Yaw,360.),-Dt*385.,Dt*385.);
  const FQuat Direction=FRotator(0,Yaw,0).Quaternion();
  Actor->SetActorLocationAndRotation(Feet-Direction.RotateVector(Fit.Sole),Direction*Fit.Align);
  // In-place 1.1 s walk at 115 cm/s. Sample by actual travel including lane
  // delays, so stopped or culled actors cannot run ahead of their feet.
  Body->SetPosition(float(Phase*Cycle),false);
 }
};
inline void StartWalkers(UWorld* World,AActor* District,RavenPlan::Streets&& Streets,
                         std::vector<RavenPlan::Point> Entries,double PavingZ)
{
 auto Traffic=MakeShared<RavenPlan::FootTraffic>(std::move(Streets),std::move(Entries));
 auto Cast=MakeShared<TArray<FStreetWalker>>();
 Cast->SetNum(RavenPlan::WalkerCount);
 int32 Ready=0;
 for(int32 I=0;I<Cast->Num();++I)
 {
  (*Cast)[I].Spawn(World,I,Traffic->people[I]);
  if((*Cast)[I].Actor.IsValid()) ++Ready;
 }
 UE_LOG(LogTemp,Display,TEXT("Ravenshollow walkers %d/%d (16 patrol routes and 34 roaming residents)"),Ready,RavenPlan::WalkerCount);
 auto Tick=[World,Traffic,Cast,PavingZ,Last=World->GetTimeSeconds()]() mutable
 {
  const auto* PC=World->GetFirstPlayerController();
  const APawn* Pawn=PC?PC->GetPawn():nullptr;
  const FVector Eye=Pawn?Pawn->GetActorLocation():FVector::ZeroVector;
  const auto Now=World->GetTimeSeconds();
  const double Elapsed=FMath::Clamp(double(Now-Last),0.,.2);
  if(Elapsed<=0.) return;
  Last=Now;
  const RavenPlan::Point Hero=FMath::Abs(Eye.Z-PavingZ)<200.?RavenPlan::Point{Eye.X,Eye.Y}:RavenPlan::Point{0.,0.};
  const int32 Steps=FMath::Max(1,FMath::CeilToInt(Elapsed/.05));
  for(int32 I=0;I<Steps;++I) Traffic->Advance(Elapsed/Steps,Hero);
  for(int32 I=0;I<Cast->Num();++I) (*Cast)[I].Show(Traffic->people[I],I,Eye,PavingZ,Elapsed);
 };
 FTimerHandle Timer;
 World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(District,MoveTemp(Tick)),1.f/30.f,true);
}
}
