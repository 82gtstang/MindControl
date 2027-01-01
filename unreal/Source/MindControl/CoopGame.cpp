#include "CryptHero.h"
#include "GuildHall.h"
#include "CrewPlan.h"
#include "FleetPlan.h"
#include "Components/CapsuleComponent.h"
#include "CryptGameMode.h"
#include "CryptHeroAnimInstance.h"
#include "CryptMonster.h"
#include "CryptTownActor.h"
#include "CryptWorldLayout.h"
#include "PassageBlast.h"
#include "PassagePlan.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/Package.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
CoopNet::Pose CoopPose(const AActor& Actor,float Hp)
{
 const auto Loc=Actor.GetActorLocation();
 return {float(Loc.X),float(Loc.Y),float(Loc.Z),float(Actor.GetActorRotation().Yaw),Hp};
}
FVector CoopPoint(const CoopNet::Pose& P){return FVector(P.x,P.y,P.z);}
int32 CoopDoorId(const AActor& Seal)
{
 if(Seal.ActorHasTag(TEXT("CastleHiddenFloor")))return 30;
 return Seal.Tags.Num()>1?FCString::Atoi(*Seal.Tags[1].ToString()):INDEX_NONE;
}
void SetCoopDoor(AActor& Seal,bool bOpen,bool bAnimate)
{
 if(Seal.IsHidden()==bOpen && Seal.GetActorEnableCollision()!=bOpen)return;
 Seal.SetActorHiddenInGame(bOpen);
 Seal.SetActorEnableCollision(!bOpen);
 if(bAnimate && bOpen)
 {
  const bool bFloor=CoopDoorId(Seal)==30;
  PassageBlast::Play(Seal.GetWorld(),Seal.GetActorLocation()+FVector(0,0,bFloor?28.:140.-PassagePlan::Height*.5),bFloor);
 }
}
}

void ACryptHero::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
 StableHorse();
 CoopLobby.Stop();
 CoopLink.Stop();
 CoopOnline.Stop();
 if(auto* Other=CoopPartner.Get())Other->Destroy();
 Super::EndPlay(EndPlayReason);
}

void ACryptHero::FinishCoop()
{
 CoopLobby.Stop();CoopLink.Stop();CoopOnline.Stop();
 if(auto* Other=CoopPartner.Get())Other->Destroy();
 CoopPartner.Reset();
 CoopEnemies.Reset();CoopObjectives.Reset();LastVisitorHit.Reset();
 bCoopActive=false;
 bPartnerOnDeck=false;
 if(bGuestSession)
 {
  // No guest save, even if backgrounded during travel. Rebuilding the
  // level also restores a first-time guest who has never created a slot.
  bLeaving=true;
  CoopMenu.Reset();
  UGameplayStatics::OpenLevel(this,GetWorld()->GetOutermost()->GetFName());
  return;
 }
 CoopMenu.Close();
 AppendEvent(TEXT("Partner left. Continuing solo."));
}

bool ACryptHero::TickCoop(float DeltaSeconds)
{
 if(bLeaving)return false;
 const double Now=FPlatformTime::Seconds();
 CoopLobby.Tick(CoopLink);
 CoopLink.Tick();
 CoopOnline.Tick();
 const bool bOnline=CoopMenu.bOnline;
 const bool bPaired=bOnline?CoopOnline.IsConnected():CoopLink.IsConnected();
 if(!bPaired && bCoopActive){FinishCoop();return !bLeaving;}
 if(bPaired && !bCoopActive)
 {
  CoopLobby.Stop();
  bCoopActive=true;
  bGuestSession=!(bOnline?CoopOnline.IsHost():CoopLink.IsHost());
  NextSnapshot=0.;LastSnapshot=Now;
  for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
   if(It->SaveId>=0)CoopEnemies.Add(It->SaveId,TWeakObjectPtr<ACryptMonster>(*It));
  for(TActorIterator<ACryptTownActor> It(GetWorld());It;++It)CoopObjectives.Emplace(*It);
  if(!bGuestSession)CoopMenu.Close();
 }
 if(bPaired)
 {
  TArray<uint8> Bytes;
  for(int32 I=0;I<32;++I)
  {
   if(!(bOnline?CoopOnline.Receive(Bytes):CoopLink.Receive(Bytes)))break;
   CoopNet::Frame Data;
   if(!CoopNet::decode(Bytes.GetData(),Bytes.Num(),!bGuestSession,Data) || !ReadCoop(Data))
   {
    FinishCoop();return false;
   }
   if(Data.kind==CoopNet::Kind::World || Data.kind==CoopNet::Kind::Guest)LastSnapshot=Now;
  }
  if(Now-LastSnapshot>12.){FinishCoop();return false;}
  // The first guest frame must be from the host's world, never the
  // guest's previous solo location or quest data.
  if(Now>=NextSnapshot && (!bGuestSession || CoopPartner.IsValid()))
  {
   SendSnapshot();
   NextSnapshot=Now+1./15.;
  }
  // An embarked partner follows the local hull in PlaceCrew. Interpolating
  // the player's older world position as well would drag them off the deck.
  if(auto* Other=CoopPartner.Get();Other && !(IsSailing() && bPartnerOnDeck))
  {
   const auto Here=Other->GetActorLocation();
   const auto NewAt=FVector::DistSquared(Here,PartnerAt)>FMath::Square(950.)?PartnerAt:
    FMath::VInterpTo(Here,PartnerAt,DeltaSeconds,18.f);
   const auto Facing=FMath::RInterpTo(Other->GetActorRotation(),FRotator(0,PartnerYaw,0),DeltaSeconds,21.f);
   Other->SetActorLocationAndRotation(NewAt,Facing,false,nullptr,ETeleportType::TeleportPhysics);
  }
 }
 if(bGameShown==MenuOpen())
 {
  bGameShown=!MenuOpen();
  if(auto* PC=Cast<APlayerController>(GetController()))
   PC->SetVirtualJoystickVisibility(bGameShown && !IsSeated() && !bInventoryOpen && !bSpellBookOpen && !bReagentShop);
  MoveAxes=FVector2D::ZeroVector;
  ConsumeMovementInputVector();
 }
 // Nobody can pause a shared world. The hero only stands still in it.
 return bGameShown || (bCoopActive && !CoopMenu.IsOpen());
}

bool ACryptHero::SendCoop(const CoopNet::Frame& Data)
{
 if(!bCoopActive || bLeaving)return false;
 const auto Payload=CoopNet::encode(Data);
 if(Payload.empty())return false;
 TArray<uint8> Bytes;
 Bytes.Append(Payload.data(),int32(Payload.size()));
 return CoopMenu.bOnline?CoopOnline.Send(Bytes):CoopLink.Send(Bytes);
}

void ACryptHero::SendSnapshot()
{
 using Motion=CoopNet::Motion;
 CoopNet::Frame Data;
 Data.kind=bGuestSession?CoopNet::Kind::Guest:CoopNet::Kind::World;
 Data.player=CoopPose(*this,Health);
 Data.player.flags=(IsVeiled()?CoopNet::Veiled:0)|(bTorchEquipped?CoopNet::Torch:0)|
                   (IsSailing()?CoopNet::Aboard:0);
 Data.weapon=uint8(EquippedWeapon);
 const float Speed=GetVelocity().Size2D();
 const Motion Clip=IsRiding()?Motion::Ride:IsClimbingStern()?Motion::Walk:IsSeated()?Motion::Sit:IsCastingMotion()?Motion::Cast:
  (OceanActionTime>0 || StrikeDuration>0 || SkillStrike.active())?(bSwordEquipped?Motion::Sword:Motion::Attack):
  bSwimmingPool?(Speed>15.f?Motion::Swim:Motion::Float):
  GetCharacterMovement()->IsFalling()?Motion::Leap:Speed>210.f?Motion::Run:Speed>8.f?Motion::Walk:Motion::Idle;
 Data.player.clip=uint8(Clip);
 if(ActiveOceanAnimation)
  Data.player.phase=FMath::Clamp(OceanClipPosition()/FMath::Max(.01f,ActiveOceanAnimation->GetPlayLength()),0.f,1.f);
 if(!bGuestSession)
 {
  static_assert(CryptQuests::Count==CoopNet::Quests);
  CaptureVoyage(Data.sea);
  Data.minutes=float(Ingredients.minutes);Data.cleared=ClearedDungeons;
  for(const auto Id:OpenSecrets)Data.breaches|=CoopNet::bit(Id);
  Data.doors=(bCastlePassageOpen?CoopNet::Floor:0)|(bBookshelfOpen?CoopNet::Shelf:0)|
   (Prison.opened?CoopNet::Stone:0)|(Prison.locked?CoopNet::Locked:0);
  for(int32 I=0;I<CryptQuests::Count;++I){Data.states[I]=QuestState[I];Data.issuers[I]=JobOrigins[I];Data.counts[I]=uint8(QuestProgress[I]);}
  for(const auto& Weak:CoopObjectives)
   if(auto* Obj=Weak.Get(); Obj && Obj->bCollected)Data.objectives|=CoopNet::objective(Obj->ObjectiveId);
  Data.foes.reserve(CoopEnemies.Num());
  for(const auto& Pair:CoopEnemies)
   if(const auto* Foe=Pair.Value.Get())
   {
    auto P=CoopPose(*Foe,Foe->GetRemainingHealth());
    P.flags=Foe->CanBeTargeted()?1:0;
    P.clip=uint8(Foe->CoopClip());
    P.phase=FMath::Clamp(Foe->CoopPhase(),0.f,1.f);
    Data.foes.push_back({uint32(Pair.Key),P});
   }
 }
 SendCoop(Data);
}

void ACryptHero::CaptureVoyage(CoopNet::Voyage& Sea) const
{
 const auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 if(!Mode || Mode->Fleet.Num()!=CoopNet::ShipCount)return;
 const int32 Current=SailingIndex();
 Sea.ship=Mode->Fleet.IsValidIndex(Current)?uint8(Current):CoopNet::NoShip;
 Sea.dock=LastPier>=0 && LastPier<CryptWorld::DockCount?uint8(LastPier):CoopNet::NoShip;
 Sea.left=CannonReload(-1);
 Sea.right=CannonReload(1);
 for(int32 I=0;I<CoopNet::ShipCount;++I)
  if(const auto* Vessel=Mode->Fleet[I].Ship.Get())
  {
   const FVector At=Vessel->GetActorLocation();
   Sea.fleet[I]={float(At.X),float(At.Y),float(At.Z),float(Vessel->GetActorRotation().Yaw),
                 uint8(Vessel->ActorHasTag(TEXT("ClaimedShip")))};
  }
}

bool ACryptHero::ApplyVoyage(const CoopNet::Frame& Data,bool bInitial)
{
 auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 if(!Mode || Mode->Fleet.Num()!=CoopNet::ShipCount)return false;
 const auto& Sea=Data.sea;
 Mode->bFleetFromHost=true;
 // Use a stable slot for every hull, including stopped patrols and ships
 // left at a different pier. Only the current vessel is interpolated.
 for(int32 I=0;I<CoopNet::ShipCount;++I)
 {
  auto* Vessel=Mode->Fleet[I].Ship.Get();
  if(!Vessel)continue;
  const auto& Hull=Sea.fleet[I];
  const FVector At(Hull.x,Hull.y,Hull.z);
  if(Hull.claimed)Vessel->Tags.AddUnique(TEXT("ClaimedShip"));
  else Vessel->Tags.Remove(FName(TEXT("ClaimedShip")));
  if(I==Sea.ship)
  {
   RemoteHull=At;
   RemoteHeading=Hull.yaw;
   if(SailingShip.Get()==Vessel)continue;
  }
  Vessel->SetActorLocationAndRotation(At,FRotator(0.,Hull.yaw,0.),false,nullptr,ETeleportType::TeleportPhysics);
 }
 if(Sea.ship!=CoopNet::NoShip)
 {
  if(!Mode->Fleet.IsValidIndex(Sea.ship))return false;
  auto* Vessel=Mode->Fleet[Sea.ship].Ship.Get();
  if(!Vessel)return false;
  if(SailingShip.Get()!=Vessel)
  {
   // A seated guest can finish a table or inn visit first. The next
   // snapshot will seat them at the guns once that interaction ends.
   if(IsSeated() || IsPreviewingSkill())return true;
   if(!Mode->PrepareFrontier(RemoteHull))return false;
   TakeStation(Vessel);
   NextSnapshot=0.;
  }
  ReloadTime[0]=Sea.left;
  ReloadTime[1]=Sea.right;
  return true;
 }
 if(IsSailing())
 {
  NextSnapshot=0.;
  if(Sea.dock<CryptWorld::DockCount)
  {
   if(!Mode->PrepareFrontier(CryptWorld::DockEnd(Sea.dock)))return false;
   LandCrew(Sea.dock);
   return true;
  }
  // A recall or respawn has no pier. Never return a guest's vessel to
  // its previous berth since the host already supplied the fleet pose.
  SailingShip.Reset();
  SailThrottle=HelmInput=ShipSpeed=0.f;
  return ArriveAtHost(CoopPoint(Data.player),Data.player.yaw);
 }
 return !bInitial || ArriveAtHost(CoopPoint(Data.player),Data.player.yaw);
}

bool ACryptHero::SetPartnerPose(const CoopNet::Frame& Data)
{
 const auto& P=Data.player;
 PartnerAt=CoopPoint(P);PartnerYaw=P.yaw;
 bPartnerOnDeck=(P.flags&CoopNet::Aboard)!=0;
 auto* Other=CoopPartner.Get();
 if(!Other)
 {
  const FTransform Spawn(FRotator(0.,PartnerYaw,0.),PartnerAt);
  Other=GetWorld()->SpawnActorDeferred<ACryptHero>(ACryptHero::StaticClass(),Spawn,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
  if(!Other)return false;
  Other->bCoopProxy=true;
  Other->CoopOwner=this;
  Other->SetActorEnableCollision(false);
  Other->FinishSpawning(Spawn);
  Other->SetActorLocationAndRotation(PartnerAt,Spawn.Rotator(),false,nullptr,ETeleportType::TeleportPhysics);
  CoopPartner=Other;
  CoopMenu.Close();
  AppendEvent(bGuestSession?TEXT("Joined the host's world."):TEXT("Your partner has joined."));
 }
 Other->Health=P.hp;
 Other->VeilTime=(P.flags&CoopNet::Veiled)?1.f:0.f;
 Other->bTorchEquipped=(P.flags&CoopNet::Torch)!=0;
 if(Other->EquippedWeapon!=ECryptWeapon(Data.weapon))
 {
  Other->EquippedWeapon=ECryptWeapon(Data.weapon);
  Other->RefreshHandWeapon(Other->EquippedWeapon);
 }
 using Motion=CoopNet::Motion;
 const auto Clip=Motion(P.clip);
 // A partner's mount is cosmetic. No money or ownership crosses the link.
 if(Clip==Motion::Ride && !bPartnerOnDeck)
 {
  if(!Other->IsRiding() && Other->DeliverHorse(PartnerAt-FVector(0,0,Other->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),P.yaw))
   Other->SetRiding(true);
 }
 else if(Other->IsRiding())Other->StableHorse();
 Other->bSwimmingPool=Clip==Motion::Swim || Clip==Motion::Float;
 // Match the transmitted walk pose to a rung in world space. This is
 // cosmetic only. A remote pose can never board, claim or move a hull.
 Other->PartnerOnRope=false;
 Other->SternVessel.Reset();
 Other->SternVisit.clear();
 if(Clip==Motion::Walk && !bPartnerOnDeck)
 {
  const auto* SeaMode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
  if(SeaMode && SeaMode->Fleet.Num()==FleetPlan::Merchant)
   for(int32 Slot=0;Slot<=FleetPlan::Merchant;++Slot)
   {
    const auto* Body=Other->GetCapsuleComponent();
    auto* Hull=SeaMode->BoardingHull(Slot);
    if(!Hull)continue;
    const auto Pose=Hull->GetActorTransform();
    const double Size=Pose.GetScale3D().X;
    const FVector Local=Pose.InverseTransformPosition(PartnerAt);
    const auto Foot=FleetPlan::LadderPath(Slot,0.,Size,Body->GetScaledCapsuleHalfHeight(),Body->GetScaledCapsuleRadius());
    // Allow one snapshot of drift from the patrol which updates every 80 ms.
    if(FMath::Abs(Local.X-Foot.x)*Size>76. || FMath::Abs(Local.Y-Foot.y)*Size>55. ||
       Local.Z*Size< -20. || (Local.Z-FleetPlan::Stern(Slot))*Size>Body->GetScaledCapsuleHalfHeight()+10.)continue;
    Other->PartnerOnRope=true;
    Other->SternVessel=Hull;
    Other->SternVisit.slot=Slot;
    break;
   }
 }
 UAnimSequence* Animation=Other->OceanIdle;
 switch(Clip)
 {
  case Motion::Ride:
  case Motion::Idle:break;
  case Motion::Walk: Animation=Other->OceanWalk;break;
  case Motion::Run: Animation=Other->OceanRun;break;
  case Motion::Leap: Animation=Other->OceanJump;break;
  case Motion::Swim: Animation=Other->OceanSwim;break;
  case Motion::Float: Animation=Other->OceanTreadWater;break;
  case Motion::Attack: Animation=Other->OceanAttack;break;
  case Motion::Sword: Animation=Other->OceanSwordAttack;break;
  case Motion::Cast: Animation=Other->OceanCast;break;
  case Motion::Sit: Animation=Other->OceanPokerSit;break;
 }
 if(!Animation)Animation=Other->OceanIdle;
 if(Animation)
 {
  const float Time=P.phase*Animation->GetPlayLength();
  if(Other->PartnerClip!=P.clip)
  {
   Other->PartnerClip=P.clip;
   Other->ActiveOceanAnimation=Animation;
   Other->StartOceanClip(Animation,Clip!=Motion::Attack && Clip!=Motion::Cast && Clip!=Motion::Sword,Time,.10f);
   Other->SetOceanClipRate(1.f);
  }
  else if(auto* Mixer=Cast<UCryptHeroAnimInstance>(Other->GetMesh()->GetAnimInstance()))
   Mixer->SetTime(Time);
 }
 return true;
}

ACryptHero* ACryptHero::CoopTarget(const ACryptMonster* Foe)
{
 auto* Other=CoopPartner.Get();
 if(!Foe || !Other || Other->IsVeiled() || Other->Health<=0.f)return this;
 const auto At=Foe->GetActorLocation();
 if(FVector::DistSquared2D(At,Other->GetActorLocation())>FMath::Square(1650.))return this;
 if(FMath::Abs(At.Z-Other->GetActorLocation().Z)>(Foe->SaveId==200?500.:165.))return this;
 if(!IsVeiled() && FVector::DistSquared(At,GetActorLocation())<=FVector::DistSquared(At,Other->GetActorLocation()))return this;
 FCollisionQueryParams Query;
 Query.AddIgnoredActor(Foe);Query.AddIgnoredActor(Other);
 return GetWorld()->LineTraceTestByChannel(At+FVector(0,0,28),Other->GetActorLocation(),ECC_Visibility,Query)?this:Other;
}

bool ACryptHero::CoopStrike(ACryptMonster* Enemy,float Rating,float Dexterity,ECryptDamage Element)
{
 if(!Enemy || !bGuestSession || !Enemy->CanBeTargeted() || Enemy->SaveId<0)return false;
 CoopNet::Frame Hit;
 Hit.kind=CoopNet::Kind::Strike;Hit.target=Enemy->SaveId;Hit.effect=uint8(Element);
 Hit.rating=FMath::Clamp(Rating,0.f,500.f);Hit.dex=FMath::Clamp(Dexterity,0.f,500.f);
 NoticeEnemy(Enemy);
 return SendCoop(Hit);
}

bool ACryptHero::ReadCoop(const CoopNet::Frame& Data)
{
 using Kind=CoopNet::Kind;
 if(Data.kind==Kind::World || Data.kind==Kind::Guest)
 {
  if(bGuestSession)
  {
   const bool bInitial=!CoopPartner.IsValid();
   ApplyCoopWorld(Data,bInitial);
   if(!ApplyVoyage(Data,bInitial))return false;
  }
  return SetPartnerPose(Data);
 }
 if(!CoopPartner.IsValid())return false;
 if(Data.kind==Kind::Volley)
 {
  if(!bGuestSession)return false;
  ReplayBroadside(Data);
  return true;
 }
 if(Data.kind==Kind::Use)
 {
  ReceiveVisit(CoopNet::Action(Data.effect),int32(Data.target));
  return true;
 }
 auto* Foe=CoopEnemies.FindRef(int32(Data.target)).Get();
 if(!Foe)return true;
 if(Data.kind==Kind::Hurt)
 {
  NoticeEnemy(Foe);
  const auto& Stats=Foe->Stats();
  const ECryptDamage Type=Data.effect==uint8(Stats.Element)?Stats.Element:ECryptDamage::Physical;
  if(Type!=ECryptDamage::Physical)ShowSpell(Foe->GetActorLocation(),GetActorLocation(),Type,Stats.Color);
  ReceiveCombatHit(Stats.Weapon,Stats.Dexterity,Type);
  return true;
 }
 // Guest sends an attempted hit. Host rechecks the target, range, line
 // of sight and cadence, then lets the regular combat code roll damage.
 const FVector To=Foe->GetActorLocation();
 const auto* Visitor=Partner();
 const bool bRanged=Data.effect!=0 || Visitor->EquippedWeapon==ECryptWeapon::Bow;
 if(!Foe->CanBeTargeted() || FVector::DistSquared(PartnerAt,To)>FMath::Square(bRanged?4400.:900.))return true;
 const double Now=FPlatformTime::Seconds();
 if(Now-LastVisitorHit.FindRef(Foe->SaveId)<.08)return true;
 FCollisionQueryParams Query;
 Query.AddIgnoredActor(Foe);Query.AddIgnoredActor(this);Query.AddIgnoredActor(Visitor);
 if(GetWorld()->LineTraceTestByChannel(PartnerAt+FVector(0,0,28),To,ECC_Visibility,Query))return true;
 LastVisitorHit.Add(Foe->SaveId,Now);
 Foe->TakeHit(FMath::Min(Data.rating,160.f),FMath::Min(Data.dex,100.f),ECryptDamage(Data.effect));
 return true;
}

void ACryptHero::ApplyCoopWorld(const CoopNet::Frame& Data,bool bInitial)
{
 Ingredients.minutes=Data.minutes;
 ClearedDungeons=Data.cleared;
 bCastlePassageOpen=(Data.doors&CoopNet::Floor)!=0;
 bBookshelfOpen=(Data.doors&CoopNet::Shelf)!=0;
 const bool bLocked=(Data.doors&CoopNet::Locked)!=0,bStone=(Data.doors&CoopNet::Stone)!=0;
 if(bInitial || Prison.locked!=bLocked || Prison.opened!=bStone)
 {
  Prison={bLocked,bStone};ApplyCellState();
 }
 OpenSecrets.Reset();
 for(int32 Id=0;Id<30;++Id)if(Data.breaches&CoopNet::bit(Id))OpenSecrets.Add(Id);
 if(auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>())
  for(const auto& Weak:Mode->PassageSeals)
   if(auto* Seal=Weak.Get())
   {
    const int32 Id=CoopDoorId(*Seal);
    const bool bOwnBlast=Seal==GuestBombSeal.Get() && GetWorld()->GetTimeSeconds()<GuestBlastUntil;
    SetCoopDoor(*Seal,Id==30?bCastlePassageOpen:OpenSecrets.Contains(Id),!bInitial && !bOwnBlast);
   }
 for(int32 I=0;I<CryptQuests::Count;++I)
 {
  const auto& Quest=CryptQuests::Data[I];
  if(!bInitial && QuestState[I]!=Data.states[I])
  {
   if(Data.states[I]==2)
   {
    ActiveWeaponMask|=1<<int32(Quest.Reward);AddTreasure(Quest.Treasure);AddExperience(75);
   }
   AppendEvent(Data.states[I]==2?Quest.Thanks:Quest.Offer);
  }
  QuestState[I]=Data.states[I];JobOrigins[I]=Data.issuers[I];QuestProgress[I]=Data.counts[I];
 }
 for(const auto& Weak:CoopObjectives)
  if(auto* Obj=Weak.Get();Obj && Obj->ObjectiveId!=INDEX_NONE)
  {
   const bool bTaken=(Data.objectives&CoopNet::objective(Obj->ObjectiveId))!=0;
   if(Obj->bCollected!=bTaken)Obj->SetCollected(bTaken);
  }
 for(const auto& Enemy:Data.foes)
  if(auto* Foe=CoopEnemies.FindRef(int32(Enemy.id)).Get())
  {
   const auto& P=Enemy.at;
   const float Before=Foe->GetRemainingHealth();
   Foe->ApplyCoopState(CoopPoint(P),P.yaw,P.hp,P.flags!=0,P.clip,P.phase);
   if(!bInitial && Before>0 && P.hp<=0 && FVector::DistSquared(GetActorLocation(),CoopPoint(P))<FMath::Square(5000.))
    ReportEnemyHit(Foe,Before);
  }
}

void ACryptHero::SendVisit(CoopNet::Action Action,int32 Target)
{
 if(!bGuestSession || Target<0)return;
 CoopNet::Frame Event;
 Event.kind=CoopNet::Kind::Use;Event.effect=uint8(Action);Event.target=Target;
 SendCoop(Event);
}

void ACryptHero::ReceiveVisit(CoopNet::Action Action,int32 Target)
{
 using Event=CoopNet::Action;
 auto* Visitor=CoopPartner.Get();
 if(bGuestSession || !Visitor)return;
 if(Action==Event::FirePort || Action==Event::FireStarboard)
 {
  const int32 Side=Action==Event::FirePort?-1:1;
  if(IsCrewHelm() && bPartnerOnDeck &&
     CrewPlan::accepts(SailingIndex(),Target,Visitor->GetHealth()>0.f,CannonReload(Side)))
   LaunchBroadside(Side);
  return;
 }
 if(Action==Event::Talk && Target>=0 && Target<CryptQuests::Count && GuildHall::Nearest(PartnerAt)!=INDEX_NONE)
 {
  PresentJob(Target,GuildHall::Nearest(PartnerAt));
  return;
 }
 if(Action==Event::Stone)
 {
  if(Prison.push(Visitor->NearCellStone()))ApplyCellState();
  return;
 }
 if(Action==Event::Shelf)
 {
  if(FVector::DistSquared(PartnerAt,FVector(CryptWorld::Castle.X-380.,-100.,1530.))<FMath::Square(420.))
   bBookshelfOpen=true;
  return;
 }
 if(Action==Event::Passage)
 {
  const bool bTimed=Target>=PassagePlan::TimedPassage;
  if(bTimed)Target-=PassagePlan::TimedPassage;
  if(Target<0 || Target>30)return;
  if(auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>())
   for(const auto& Weak:Mode->PassageSeals)
    if(auto* Seal=Weak.Get();Seal && CoopDoorId(*Seal)==Target && !Seal->IsHidden() &&
       FVector::DistSquared(PartnerAt,Seal->GetActorLocation())<FMath::Square(750.))
    {
     if(bTimed)
     {
      if(Visitor->BurningBomb.IsValid())return;
      Visitor->BurningBomb=PassageBlast::Plant(Visitor,Target==30,
       [Host=TWeakObjectPtr<ACryptHero>(this),Guest=CoopPartner,Door=Weak,Target](FVector)
       {
        if(auto* Other=Guest.Get())Other->BurningBomb.Reset();
        auto* LocalHost=Host.Get();
        auto* Panel=Door.Get();
        if(!LocalHost || !Panel || Panel->IsHidden() || !Guest.IsValid() || LocalHost->CoopPartner.Get()!=Guest.Get())return;
        if(Target==30)LocalHost->bCastlePassageOpen=true;
        else LocalHost->OpenSecrets.Add(Target);
        SetCoopDoor(*Panel,true,false);
       });
      return;
     }
     if(Target==30)bCastlePassageOpen=true;
     else OpenSecrets.Add(Target);
     SetCoopDoor(*Seal,true,true);return;
    }
  return;
 }
 for(const auto& Weak:CoopObjectives)
 {
  auto* Obj=Weak.Get();
  if(!Obj || Obj->bCollected || FVector::DistSquared(PartnerAt,Obj->GetActorLocation())>FMath::Square(480.))continue;
  const int32 I=Obj->QuestIndex;
  if(I<0 || I>=CryptQuests::Count)continue;
  const auto& Quest=CryptQuests::Data[I];
  if(Action==Event::Collect && !Obj->bQuestGiver && Obj->ObjectiveId==Target && (I==1 || QuestState[I]==1))
  {
   Obj->SetCollected(true);
   QuestProgress[I]=FMath::Min(QuestProgress[I]+1,Quest.Target);
   AppendEvent(Quest.Objective);return;
  }
  if(Action!=Event::Talk || !Obj->bQuestGiver || I!=Target)continue;
  PresentJob(I,INDEX_NONE);
  return;
 }
}
