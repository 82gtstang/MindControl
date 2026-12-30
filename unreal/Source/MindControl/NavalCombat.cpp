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

 // Spawn both stations or neither. A partial local spawn must not consume
 // the battery's reload or announce a volley that the host didn't fire.
 constexpr int32 Guns=UE_ARRAY_COUNT(NavalPlan::Stations);
 static_assert(Guns==2);
 struct Launch { FVector Start,Velocity; };
 template<class Rounds>
 static bool SpawnVolley(UWorld* SeaWorld,AActor* Ship,const Launch (&GunsFired)[Guns],Rounds& Active,bool bWarning=false)
 {
  AActor* Balls[Guns]{};
  for(int32 I=0;I<Guns;++I)
  {
   Balls[I]=SpawnRound(SeaWorld,GunsFired[I].Start,GunsFired[I].Velocity);
   if(Balls[I])continue;
   for(int32 J=0;J<I;++J)Balls[J]->Destroy();
   return false;
  }
  for(int32 I=0;I<Guns;++I)
  {
   const auto& Shot=GunsFired[I];
   auto& Round=Active.AddDefaulted_GetRef();
   Round.Ball=Balls[I];
   Round.Source=Ship;
   Round.bWarning=bWarning;
   Round.Origin=Shot.Start;
   Round.Initial=Shot.Velocity;
   Round.WaterTime=NavalPlan::SeaTime(Shot.Velocity.Z,Shot.Start.Z-CryptWorld::SeaLevel);
   NavalEffects::Muzzle(SeaWorld,Shot.Start,Shot.Velocity.GetSafeNormal());
  }
  return true;
 }

 static CoopNet::Frame PackVolley(int32 Index,int32 Side,const Launch (&Shots)[Guns])
 {
  CoopNet::Frame Volley;
  Volley.kind=CoopNet::Kind::Volley;
  Volley.target=uint32(Index);
  Volley.effect=Side>0?1:0;
  for(int32 I=0;I<NavalCombat::Guns;++I)
  {
   const FVector& P=Shots[I].Start;
   const FVector& V=Shots[I].Velocity;
   Volley.shots[I]={float(P.X),float(P.Y),float(P.Z),float(V.X),float(V.Y),float(V.Z)};
  }
  return Volley;
 }

 // Only the crimson patrol opens fire. Give the player an opportunity to
 // evade, stun it or slip out of the arc, without ever disabling the helm.
 template<class Rounds>
 static bool OpenFire(UWorld* SeaWorld,AActor* Patrol,AActor* Target,int32 Side,
                      Rounds& Active,CoopNet::Frame& Message)
 {
  const FVector Bow=Patrol->GetActorForwardVector();
  const FVector Out=Patrol->GetActorRightVector()*double(Side);
  const FVector Rail=Patrol->GetActorLocation()+Out*NavalPlan::Lip+
   FVector::UpVector*(FleetPlan::Deck+NavalPlan::Height);
  const FVector Mark=Target->GetActorLocation()+FVector(0.,0.,106.*Target->GetActorScale3D().Z);
  Launch Shots[Guns];
  for(int32 I=0;I<Guns;++I)
  {
   const FVector Start=Rail+Bow*NavalPlan::Stations[I];
   const FVector Delta=Mark-Start;
   const auto Aim=NavalPlan::Aim(Delta|Bow,Delta|Out,0.,0.,Delta.Z);
   Shots[I]={Start,Bow*Aim.along+Out*Aim.outward+FVector::UpVector*Aim.up};
  }
  if(!SpawnVolley(SeaWorld,Patrol,Shots,Active,true))return false;
  Message=PackVolley(CaptainWarning::Crimson,Side,Shots);
  return true;
 }
}

void ACryptHero::FireBroadside(int32 Side)
{
 if((Side!=-1 && Side!=1) || !IsSailing() || bCoopProxy || bLeaving || CoopMenu.IsOpen() ||
    CannonReload(Side)>0.f || bInventoryOpen || bSpellBookOpen || bReagentShop ||
    IsSeated() || bBowAiming || Health<=0.f || IsPreviewingSkill()) return;
 if(!bCoopActive)
 {
  if(!bGuestSession)LaunchBroadside(Side);
  return;
 }
 // In a crew only the gunner can request fire. Neither aiming nor
 // cooldowns are decided by the requesting phone.
 if(!bGuestSession || !CoopPartner.IsValid())return;
 const int32 Index=SailingIndex();
 if(Index<0 || Index>=CoopNet::ShipCount)return;
 CoopNet::Frame Request;
 Request.kind=CoopNet::Kind::Use;
 Request.target=uint32(Index);
 Request.effect=uint8(Side<0?CoopNet::Action::FirePort:CoopNet::Action::FireStarboard);
 if(SendCoop(Request))ReloadTime[Side>0?1:0]=.15f;
}

void ACryptHero::LaunchBroadside(int32 Side)
{
 AActor* Vessel=SailingShip.Get();
 if(!Vessel || bGuestSession || bCoopProxy || bLeaving || (Side!=-1 && Side!=1) ||
    Health<=0.f || CannonReload(Side)>0.f)return;
 const int32 Index=bCoopActive?SailingIndex():INDEX_NONE;
 if(bCoopActive && (Index<0 || Index>=CoopNet::ShipCount || !CoopPartner.IsValid() ||
    CoopPartner->GetHealth()<=0.f))return;
 UWorld* SeaWorld=GetWorld();
 const FVector At=Vessel->GetActorLocation(),Bow=Vessel->GetActorForwardVector();
 const FVector Out=Vessel->GetActorRightVector()*double(Side);
 const double Scale=Vessel->GetActorScale3D().X;
 const FVector Rail=At+Out*(NavalPlan::Lip*Scale)+FVector::UpVector*((FleetPlan::Deck+NavalPlan::Height)*Scale);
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
   if(Distance>=BestDistance || (Offset|Out)<=NavalPlan::Lip*Scale ||
      !NavalPlan::InArc(Offset|Bow,Offset|Out)) continue;
   AimShip=Other;
   Drift=Candidate.Drift;
   BestDistance=Distance;
  }

 NavalCombat::Launch Shots[NavalCombat::Guns];
 for(int32 I=0;I<NavalCombat::Guns;++I)
 {
  const FVector Start=Rail+Bow*(NavalPlan::Stations[I]*Scale);
  NavalPlan::Solution Aim{0.,NavalPlan::Speed,NavalPlan::Lift};
  if(AimShip)
  {
   const FVector Delta=AimShip->GetActorLocation()+FVector(0.,0.,106.*AimShip->GetActorScale3D().Z)-Start;
   Aim=NavalPlan::Aim(Delta|Bow,Delta|Out,Drift|Bow,Drift|Out,Delta.Z);
  }
  const FVector Velocity=Bow*Aim.along+Out*Aim.outward+FVector::UpVector*Aim.up;
  Shots[I]={Start,Velocity};
 }
 if(!NavalCombat::SpawnVolley(SeaWorld,Vessel,Shots,FlyingShots))return;
 ReloadTime[Side>0?1:0]=float(NavalPlan::Reload);
 if(PunchSound) UGameplayStatics::PlaySoundAtLocation(this,PunchSound,Rail,MasterVolume*EffectsVolume,.5f);
 if(!bCoopActive)return;
 SendCoop(NavalCombat::PackVolley(Index,Side,Shots));
}

void ACryptHero::ReplayBroadside(const CoopNet::Frame& Data)
{
 auto* Vessel=SailingShip.Get();
 if(!Vessel || !bCoopActive || !bGuestSession || bLeaving || Data.kind!=CoopNet::Kind::Volley ||
    Data.effect>1 || Data.target>=CoopNet::ShipCount)return;
 const bool bIncoming=int32(Data.target)!=SailingIndex();
 if(bIncoming)
 {
  // Only the host can send a Volley. An enemy volley originates at the
  // patrol's own hull, never spends the guest's reload and cannot claim it.
  auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
  if(Data.target!=CaptainWarning::Crimson || !Mode || !Mode->Fleet.IsValidIndex(CaptainWarning::Crimson))return;
  Vessel=Mode->Fleet[CaptainWarning::Crimson].Ship.Get();
  if(!Vessel || Vessel->ActorHasTag(TEXT("ClaimedShip")))return;
 }
 NavalCombat::Launch Shots[NavalCombat::Guns];
 for(int32 I=0;I<NavalCombat::Guns;++I)
 {
  const auto& Wire=Data.shots[I];
  Shots[I]={FVector(Wire.x,Wire.y,Wire.z),FVector(Wire.vx,Wire.vy,Wire.vz)};
  if(Shots[I].Start.Z<=CryptWorld::SeaLevel ||
     FVector::DistSquared(Shots[I].Start,Vessel->GetActorLocation())>FMath::Square(4000.))return;
 }
 if(!bIncoming)ReloadTime[Data.effect]=float(NavalPlan::Reload);
 if(!NavalCombat::SpawnVolley(GetWorld(),Vessel,Shots,FlyingShots,bIncoming))return;
 if(PunchSound)UGameplayStatics::PlaySoundAtLocation(this,PunchSound,Shots[0].Start,MasterVolume*EffectsVolume,.5f);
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
 if(DeltaSeconds<=0.f)return;
 UWorld* SeaWorld=GetWorld();
 if(auto* Mode=SeaWorld->GetAuthGameMode<ACryptGameMode>();Mode && Mode->Fleet.IsValidIndex(CaptainWarning::Crimson))
 {
  auto& Encounter=Mode->CrimsonEncounter;
  const auto& Watch=Mode->Fleet[CaptainWarning::Crimson];
  auto* Patrol=Watch.Ship.Get();
  auto* Ours=SailingShip.Get();
  const bool bSpotted=Patrol && !IsClimbingStern() && GetSneakShip()==Patrol && !IsVeiled() &&
    !Patrol->ActorHasTag(TEXT("ClaimedShip")) && !bLeaving && Health>0.f;
  const bool bExposed=Ours && Patrol && Patrol!=Ours && Watch.Route==0 &&
    !Patrol->ActorHasTag(TEXT("ClaimedShip")) && !bLeaving && Health>0.f &&
    !IsSneakingAboard() && !IsClimbingStern();
  const bool bReading=bInventoryOpen || bSpellBookOpen || bReagentShop || bBowAiming || IsPreviewingSkill();
  const FVector Gap=bExposed?Ours->GetActorLocation()-Patrol->GetActorLocation():FVector::ZeroVector;
  Encounter.advance(bExposed || bSpotted,Gap.SizeSquared2D(),bReading?0.:DeltaSeconds);
  if(bExposed && !bReading && !bGuestSession)
  {
   const int32 Side=Encounter.openingSide(Gap|Patrol->GetActorForwardVector(),Gap|Patrol->GetActorRightVector(),
                                        SeaWorld->GetTimeSeconds()<Watch.StoppedUntil);
   CoopNet::Frame Warning;
   if(Side && NavalCombat::OpenFire(SeaWorld,Patrol,Ours,Side,FlyingShots,Warning))
   {
    Encounter.fired=true;
    if(PunchSound)UGameplayStatics::PlaySoundAtLocation(this,PunchSound,Patrol->GetActorLocation(),MasterVolume*EffectsVolume,.5f);
    if(bCoopActive)SendCoop(Warning);
   }
  }
 }
 if(FlyingShots.IsEmpty())return;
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
  const bool bWarningRound=Round.bWarning;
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
  // The opening salvo cannot stun a passing neutral vessel or award
  // the crew a patrol hit for a round they did not fire.
  if(bWarningRound)
  {
   if(IsSailing() && Contact.GetActor()==SailingShip.Get())AppendEvent(TEXT("The crimson patrol hit our hull!"));
   continue;
  }
  // The guest shows the impact. Only the host may stop a patrol.
  if(bGuestSession)continue;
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
