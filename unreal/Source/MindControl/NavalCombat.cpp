#include "CryptHero.h"
#include "CryptGameMode.h"
#include "CryptWorldLayout.h"
#include "FleetPlan.h"
#include "NavalPlan.h"
#include "NavalEffects.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

namespace NavalCombat
{
 // Only the round is solid in the simulation. The short streak makes a
 // moving iron ball readable against dark water on a small phone screen.
 static AActor* SpawnRound(UWorld* World,const FVector& Origin,const FVector& Velocity)
 {
  auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  if(!Sphere || !Basic) return nullptr;
  auto* Actor=World->SpawnActor<AStaticMeshActor>(Origin,Velocity.Rotation());
  if(!Actor) return nullptr;
  const auto Fit=[&](UStaticMeshComponent* Part,FLinearColor Paint,FVector Scale)
  {
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetCanEverAffectNavigation(false);
   Part->SetCastShadow(false);
   Part->SetStaticMesh(Sphere);
   Part->SetRelativeScale3D(Scale);
   if(auto* Tint=UMaterialInstanceDynamic::Create(Basic,Part))
   {
    Tint->SetVectorParameterValue(TEXT("Color"),Paint);
    Part->SetMaterial(0,Tint);
   }
  };
  // The trail uses absolute scale and a parent-relative attachment offset.
  Fit(Actor->GetStaticMeshComponent(),FLinearColor(.022f,.018f,.015f),FVector(NavalPlan::Radius/50.));
  auto* Trail=NewObject<UStaticMeshComponent>(Actor);
  Actor->AddInstanceComponent(Trail);
  Trail->SetupAttachment(Actor->GetRootComponent());
  Trail->SetAbsolute(false,false,true);
  Fit(Trail,FLinearColor(1.f,.44f,.095f),FVector(1.75,.12,.12));
  Trail->SetRelativeLocation(FVector(-95.*50./NavalPlan::Radius,0.,0.));
  Trail->RegisterComponent();
  Actor->SetLifeSpan(5.f);
  return Actor;
 }
}

void ACryptHero::FireBroadside(int32 Side)
{
 AActor* Vessel=SailingShip.Get();
 if(!Vessel || CannonReload(Side)>0.f || bInventoryOpen || bSpellBookOpen || bReagentShop ||
    IsSeated() || bBowAiming || Health<=0.f || IsPreviewingSkill()) return;
 UWorld* SeaWorld=GetWorld();
 const FVector At=Vessel->GetActorLocation(),Bow=Vessel->GetActorForwardVector();
 const FVector Out=Vessel->GetActorRightVector()*double(Side);
 const FVector Rail=At+Out*NavalPlan::Lip+FVector::UpVector*(FleetPlan::Deck+NavalPlan::Height);
 // Pick the nearest in-arc target once. No homing or re-aiming in flight.
 double BestDistance=NavalPlan::Range*NavalPlan::Range+1.;
 AActor* AimShip=nullptr;
 FVector Drift=FVector::ZeroVector;
 if(auto* Mode=SeaWorld->GetAuthGameMode<ACryptGameMode>())
  for(const auto& Candidate:Mode->Fleet)
  {
   AActor* Other=Candidate.Ship.Get();
   if(!Other || Other==Vessel) continue;
   const FVector Offset=Other->GetActorLocation()-At;
   const double Distance=Offset.SizeSquared2D();
   if(Distance>=BestDistance || !NavalPlan::InArc(Offset|Bow,Offset|Out)) continue;
   AimShip=Other;
   Drift=Candidate.Drift;
   BestDistance=Distance;
  }

 bool bFired=false;
 for(double Station:NavalPlan::Stations)
 {
  const FVector Start=Rail+Bow*Station;
  NavalPlan::Solution Aim{0.,NavalPlan::Speed,NavalPlan::Lift};
  if(AimShip)
  {
   const FVector Delta=AimShip->GetActorLocation()+FVector(0.,0.,106.)-Start;
   Aim=NavalPlan::Aim(Delta|Bow,Delta|Out,Drift|Bow,Drift|Out,Delta.Z);
  }
  const FVector Velocity=Bow*Aim.along+Out*Aim.outward+FVector::UpVector*Aim.up;
  auto* Ball=NavalCombat::SpawnRound(SeaWorld,Start,Velocity);
  if(!Ball) continue;
  auto& Round=FlyingShots.AddDefaulted_GetRef();
  Round.Ball=Ball;
  Round.Source=Vessel;
  Round.Origin=Start;
  Round.Initial=Velocity;
  Round.WaterTime=NavalPlan::SeaTime(Aim.up,Start.Z-CryptWorld::SeaLevel);
  NavalEffects::Muzzle(SeaWorld,Start,Velocity.GetSafeNormal());
  bFired=true;
 }
 if(!bFired) return;
 ReloadTime[Side>0?1:0]=float(NavalPlan::Reload);
 if(PunchSound) UGameplayStatics::PlaySoundAtLocation(this,PunchSound,Rail,MasterVolume*EffectsVolume,.5f);
}

void ACryptHero::ClearCannonballs()
{
 for(auto& Round:FlyingShots)
  if(AActor* Ball=Round.Ball.Get()) Ball->Destroy();
 FlyingShots.Reset();
}

void ACryptHero::UpdateCannonballs(float DeltaSeconds)
{
 for(float& Remaining:ReloadTime) Remaining=FMath::Max(0.f,Remaining-DeltaSeconds);
 if(FlyingShots.IsEmpty() || DeltaSeconds<=0.f) return;
 UWorld* SeaWorld=GetWorld();
 for(int32 I=FlyingShots.Num()-1;I>=0;--I)
 {
  auto& Round=FlyingShots[I];
  AActor* Ball=Round.Ball.Get();
  if(!Ball){FlyingShots.RemoveAtSwap(I);continue;}
  FCollisionQueryParams Query(SCENE_QUERY_STAT(Broadside),false,this);
  if(const AActor* SourceShip=Round.Source.Get()) Query.AddIgnoredActor(SourceShip);
  const double EndAge=FMath::Min(Round.WaterTime,Round.Age+DeltaSeconds);
  FVector Last=Ball->GetActorLocation();
  FHitResult Contact;
  bool bSolid=false;
  // Sweep the whole trajectory even when an Android frame stalls. Keep
  // segments short enough that the sag of each arc is below a centimetre.
  while(Round.Age<EndAge)
  {
   Round.Age=FMath::Min(EndAge,Round.Age+.06);
   FVector Next=Round.Origin+Round.Initial*Round.Age;
   Next.Z=Round.Origin.Z+NavalPlan::Rise(Round.Initial.Z,Round.Age);
   if(SeaWorld->SweepSingleByChannel(Contact,Last,Next,FQuat::Identity,ECC_Visibility,
      FCollisionShape::MakeSphere(float(NavalPlan::Radius)),Query))
   {
    bSolid=true;
    break;
   }
   Last=Next;
  }
  if(!bSolid && Round.Age<Round.WaterTime)
  {
   const FVector Tangent=Round.Initial-FVector::UpVector*(NavalPlan::Gravity*Round.Age);
   Ball->SetActorLocationAndRotation(Last,Tangent.Rotation());
   continue;
  }
  Ball->Destroy();
  FlyingShots.RemoveAtSwap(I);
  if(!bSolid)
  {
   NavalEffects::Splash(SeaWorld,Last);
   if(SwimSound) UGameplayStatics::PlaySoundAtLocation(this,SwimSound,Last,MasterVolume*SwimmingVolume,.77f);
   continue;
  }
  NavalEffects::Hit(SeaWorld,Contact.ImpactPoint);
  if(PunchSound) UGameplayStatics::PlaySoundAtLocation(this,PunchSound,Contact.ImpactPoint,MasterVolume*EffectsVolume,.74f);
  if(auto* Mode=SeaWorld->GetAuthGameMode<ACryptGameMode>())
   for(auto& TargetVessel:Mode->Fleet)
   {
    AActor* Struck=TargetVessel.Ship.Get();
    if(!Struck || Struck!=Contact.GetActor()) continue;
    const double Now=SeaWorld->GetTimeSeconds();
    const bool bPatrol=TargetVessel.Route!=INDEX_NONE && !Struck->ActorHasTag(TEXT("ClaimedShip"));
    if(Now>=TargetVessel.StoppedUntil)
     AppendEvent(bPatrol?TEXT("Direct hit! Patrol stopped for 7 seconds."):TEXT("Cannonball hit the hull."));
    TargetVessel.Drift=FVector::ZeroVector;
    TargetVessel.StoppedUntil=Now+NavalPlan::Stun;
    break;
   }
 }
}
