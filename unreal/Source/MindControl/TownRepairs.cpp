#include "TownRepairs.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/EngineTypes.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "CryptGameMode.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GildedCrownAnimInstance.h"
#include "CryptHero.h"
#include "TownLabels.h"
#include "MarketGestures.h"
#include "TownFragments.inl"
#include "RepairCrew.inl"

namespace TownRepairs
{
 namespace Detail
 {
  constexpr int32 MaxRepairs=2;
  constexpr double Range=300.;
  struct FJob;
  struct FPlot
  {
   TWeakObjectPtr<UStaticMeshComponent> House;
   FVector Door=FVector::ForwardVector;
   TWeakPtr<FJob> Active;
  };

  // Game thread only. The registry owns neither the worlds nor their jobs.
  // A world timer holds the job, and stale plots are discarded on travel.
  static TArray<FPlot>& Plots()
  {
   static TArray<FPlot> Records;
   Records.RemoveAllSwap([](const FPlot& P){return !P.House.IsValid();});
   return Records;
  }

  static bool Eligible(const TCHAR* Name)
  {
   return Name && (!FCString::Strcmp(Name,TEXT("H5_Cottage_OneStory")) ||
                   !FCString::Strcmp(Name,TEXT("Blacksmith_Shop")) ||
                   !FCString::Strcmp(Name,TEXT("General_Store")));
  }

  // Use the oriented footprint and include the player's full capsule. A
  // reconstructed wall stays passable until the last player exits safely.
  static bool Occupied(UWorld* World,UStaticMeshComponent* Building)
  {
   const auto Bounds=Building->GetStaticMesh()->GetBounds();
   const FTransform Frame=Building->GetComponentTransform();
   const auto Inside=[&](const APawn* Pawn)
   {
    if(!IsValid(Pawn))return false;
    const ACharacter* Person=Cast<ACharacter>(Pawn);
    const UCapsuleComponent* Capsule=Person?Person->GetCapsuleComponent():nullptr;
    const double Radius=Capsule?Capsule->GetScaledCapsuleRadius():60.;
    const double Height=Capsule?Capsule->GetScaledCapsuleHalfHeight():110.;
    const FVector Where=Capsule?Capsule->GetComponentLocation():Pawn->GetActorLocation();
    const FVector Distance=(Frame.InverseTransformPosition(Where)-Bounds.Origin).GetAbs();
    const FVector Extent=Bounds.BoxExtent+FVector(Radius+15.,Radius+15.,Height+15.);
    return Distance.X<=Extent.X && Distance.Y<=Extent.Y && Distance.Z<=Extent.Z;
   };
   for(auto It=World->GetPlayerControllerIterator();It;++It)
   {
    const APlayerController* PC=It->Get();
    const APawn* Pawn=PC?PC->GetPawn():nullptr;
    if(Inside(Pawn))return true;
    if(const auto* Player=Cast<ACryptHero>(Pawn))
     if(Inside(Player->Partner()))return true;
   }
   return false;
  }

  struct FJob
  {
   TWeakObjectPtr<UStaticMeshComponent> House;
   FTownFragments Pieces;
   FRepairCrew Crew;
   FTimerHandle Clock;
   decltype(ECollisionEnabled::NoCollision) Collision=ECollisionEnabled::NoCollision;
   FVector Origin=FVector::ZeroVector;
   double Start=0.,NextCheck=0.,Last=-1.;
   bool bRebuilt=false,bSolid=false,bDeparted=false;

   void Tick(UWorld* World)
   {
    auto* Building=House.Get();
    if(!Building || !Building->GetStaticMesh())
    {
     Pieces.Close();
     Crew.Close();
     World->GetTimerManager().ClearTimer(Clock);
     return;
    }
    const double Seconds=World->GetTimeSeconds()-Start;
    // A repeating timer can fire several times in a slow mobile frame.
    if(Seconds<=Last)return;
    Last=Seconds;
    if(!bRebuilt)
    {
     Pieces.Animate(Seconds);
     if(Seconds>=76.)
     {
      Building->SetVisibility(true,false);
      Pieces.Close();
      bRebuilt=true;
     }
    }
    if(bRebuilt && !bSolid && Seconds>=NextCheck)
    {
     NextCheck=Seconds+.2;
     if(!Occupied(World,Building))
     {
      Building->SetCollisionEnabled(Collision);
      bSolid=true;
     }
    }
    if(!bDeparted)
    {
     if(Seconds<82.)Crew.Tick(Seconds);
     else {Crew.Close();bDeparted=true;}
    }
    if(bDeparted && bSolid)World->GetTimerManager().ClearTimer(Clock);
   }
  };
 }

 UStaticMeshComponent* Place(UWorld* World,const TCHAR* AssetName,UStaticMeshComponent* Prototype,
                             const FTransform& WorldPose,FVector DoorFacing,float CullDistance)
 {
  if(!Detail::Eligible(AssetName) || !IsValid(World) || !IsValid(Prototype) ||
     !Prototype->GetStaticMesh())return nullptr;
  AActor* Owner=World->SpawnActor<AActor>();
  if(!Owner)return nullptr;
  auto* House=NewObject<UStaticMeshComponent>(Owner);
  Owner->AddInstanceComponent(House);
  Owner->SetRootComponent(House);
  House->SetMobility(EComponentMobility::Static);
  House->SetStaticMesh(Prototype->GetStaticMesh());
  House->SetWorldTransform(WorldPose);
  for(int32 Slot=0;Slot<Prototype->GetNumMaterials();++Slot)
   House->SetMaterial(Slot,Prototype->GetMaterial(Slot));
  House->SetCollisionProfileName(Prototype->GetCollisionProfileName());
  House->SetCanEverAffectNavigation(false);
  House->SetCastShadow(true);
  if(CullDistance>0.f)House->SetCullDistance(CullDistance);
  House->RegisterComponent();
  if(!House->IsRegistered())
  {
   Owner->Destroy();
   return nullptr;
  }
  auto& Record=Detail::Plots().AddDefaulted_GetRef();
  Record.House=House;
  Record.Door=DoorFacing.GetSafeNormal2D();
  if(Record.Door.IsNearlyZero())Record.Door=WorldPose.TransformVectorNoScale(FVector(0.,-1.,0.));
  return House;
 }

 void SetDoorFacing(UStaticMeshComponent* Building,FVector DoorFacing)
 {
  if(!Building || DoorFacing.IsNearlyZero())return;
  for(auto& Plot:Detail::Plots())
   if(Plot.House.Get()==Building){Plot.Door=DoorFacing.GetSafeNormal2D();return;}
 }

 void Blast(UWorld* World,const FVector& Center)
 {
  if(!IsValid(World) || Center.ContainsNaN())return;
  const auto* Hero=Cast<ACryptHero>(UGameplayStatics::GetPlayerPawn(World,0));
  if(!Hero || Hero->IsCoopGuest())return;
  auto& Records=Detail::Plots();
  int32 Active=0;
  TArray<int32> Nearby;
  for(int32 I=0;I<Records.Num();++I)
  {
   const auto& Plot=Records[I];
   auto* House=Plot.House.Get();
   if(!House || House->GetWorld()!=World)continue;
   if(const auto Job=Plot.Active.Pin())
   {
    if(++Active>=Detail::MaxRepairs || FVector::DistSquared(Job->Origin,Center)<FMath::Square(50.))return;
    continue;
   }
   if(!House->IsVisible() || !House->IsRegistered() || !House->GetStaticMesh())continue;
   const auto Bounds=House->GetStaticMesh()->GetBounds();
   const FVector Local=House->GetComponentTransform().InverseTransformPosition(Center);
   const FVector Delta=(Local-Bounds.Origin).GetAbs()-Bounds.BoxExtent;
   const FVector Gap=Delta.ComponentMax(FVector::ZeroVector);
   if(Gap.SizeSquared()<=FMath::Square(Detail::Range))Nearby.Add(I);
  }
  if(Nearby.IsEmpty())return;

  // Only trace against the few eligible oriented boxes in range. Test the
  // actual complex shell, including impacts from behind or inside a wall.
  FCollisionQueryParams Probe(SCENE_QUERY_STAT(TownRepairHit),true,Hero);
  double Best=FMath::Square(Detail::Range);
  int32 Pick=INDEX_NONE;
  for(int32 I:Nearby)
  {
   auto* Candidate=Records[I].House.Get();
   if(!Candidate)continue;
   const FVector Wall=Candidate->GetComponentTransform().TransformPosition(Candidate->GetStaticMesh()->GetBounds().Origin);
   const FVector Toward=(Wall-Center).GetSafeNormal2D();
   for(int32 Ray=-3;Ray<16;++Ray)
   {
    const double Angle=Ray*.392699081698724;
    const FVector Aim=Ray==-3?Toward:(Ray==-2?FVector::UpVector:
        (Ray==-1?-FVector::UpVector:FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)));
    if(Aim.IsNearlyZero())continue;
    FHitResult Hit;
    if(!Candidate->LineTraceComponent(Hit,Center,Center+Aim*Detail::Range,Probe))continue;
    const double Dist=FVector::DistSquared(Center,Hit.ImpactPoint);
    if(Dist>Best)continue;
    // A town wall or another shop between the blast and this façade
    // shields it. Stop just short of the surface to avoid a self-hit.
    FHitResult Blocker;
    if(Dist>4. && World->LineTraceSingleByChannel(Blocker,Center,Hit.ImpactPoint-Aim,
       ECC_Visibility,Probe) && Blocker.GetComponent()!=Candidate)continue;
    Pick=I;
    Best=Dist;
   }
  }
  if(Pick==INDEX_NONE)return;
  auto& Plot=Records[Pick];
  auto* Building=Plot.House.Get();
  if(!Building || Plot.Active.IsValid())return;
  auto Job=MakeShared<Detail::FJob>();
  Job->House=Building;
  Job->Origin=Center;
  Job->Collision=Building->GetCollisionEnabled();
  if(!Job->Pieces.Break(Building,Center))
  {
   UE_LOG(LogTemp,Warning,TEXT("Repair mesh unavailable for %s, leaving it intact"),*GetNameSafe(Building->GetStaticMesh()));
   return;
  }
  Plot.Active=Job;
  const FVector Door=Plot.Door;
  const FTransform Frame=Building->GetComponentTransform();
  const auto Bounds=Building->GetStaticMesh()->GetBounds();
  const FVector Ground=Frame.TransformPosition(Bounds.Origin-FVector(0.,0.,Bounds.BoxExtent.Z));
  const FVector Axis=Frame.InverseTransformVectorNoScale(Door).GetAbs();
  const double HalfDepth=Axis.X*Bounds.BoxExtent.X+Axis.Y*Bounds.BoxExtent.Y;
  const double HalfWidth=Axis.Y*Bounds.BoxExtent.X+Axis.X*Bounds.BoxExtent.Y;
  Building->SetVisibility(false,false);
  Building->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Job->Start=World->GetTimeSeconds();
  Job->Crew.Spawn(World,Ground,Door,HalfWidth,HalfDepth);
  World->GetTimerManager().SetTimer(Job->Clock,FTimerDelegate::CreateWeakLambda(World,
   [World,Job](){Job->Tick(World);}),1.f/30.f,true);
 }
}
