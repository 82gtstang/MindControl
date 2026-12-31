#include "TownCombat.h"
#include "TownWatchRules.h"
#include "CryptGameMode.h"
#include "CryptHero.h"
#include "CryptSaveGame.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace TownCombat
{
using TownWatch::Duty;

struct FResident
{
 TWeakObjectPtr<AActor> Actor;
 bool Guard=false,Sentry=false;
 float HP=40.f;
 double Wake=0.;
 TownWatch::Response Alert;
 FVector Feet=FVector::ZeroVector,Post=FVector::ZeroVector,Goal=FVector::ZeroVector;
 double Clock=0.,Phase=0.,Yaw=0.,SightAt=0.,Speed=0.,Stuck=0.;
 bool Placed=false,Sight=false;
 int Side=1;
};
}

// Lifetime is the current GameMode, never a static map shared by multiple worlds.
// Streaming actors can be replaced independently of their permanent roster slots.
struct FTownCombatState
{
 TMap<FString,TownCombat::FResident> People;
 TMap<TWeakObjectPtr<AActor>,FString> Names;
 TMap<FString,float> Unloaded;
 double LastNotice=-10.;
};

namespace TownCombat
{
static FTownCombatState* State(const AActor* Owner)
{
 UWorld* World=Owner?Owner->GetWorld():nullptr;
 auto* Mode=World?World->GetAuthGameMode<ACryptGameMode>():nullptr;
 return Mode?Mode->TownWatchState.Get():nullptr;
}

static FResident* Find(AActor* Person)
{
 auto* Data=State(Person);
 if(!Data)return nullptr;
 const FString* Id=Data->Names.Find(TWeakObjectPtr<AActor>(Person));
 return Id?Data->People.Find(*Id):nullptr;
}

static void Conscious(FResident& R,bool Up)
{
 auto* Person=R.Actor.Get();
 if(!Person)return;
 static const FName Tag(TEXT("TownIncapacitated"));
 if(Up)
 {
  if(Person->Tags.Remove(Tag) && !Person->ActorHasTag(TEXT("TownManagedVisibility")))
   Person->SetActorHiddenInGame(false);
 }
 else
 {
  Person->Tags.AddUnique(Tag);
  Person->SetActorHiddenInGame(true);
 }
}

bool Down(const AActor* Person)
{
 static const FName Tag(TEXT("TownIncapacitated"));
 return Person && Person->ActorHasTag(Tag);
}

static void Recover(ACryptGameMode* Mode)
{
 auto* Data=State(Mode);
 if(!Data)return;
 const double Now=Mode->GetWorld()->GetTimeSeconds();
 for(auto& Pair:Data->People)
 {
  auto& R=Pair.Value;
  if(R.HP>0.f || R.Wake>Now)continue;
  R.HP=TownWatch::MaxHP(R.Guard);
  R.Wake=0.;
  Conscious(R,true);
 }
}

static FTownCombatState& Ensure(ACryptGameMode* Mode)
{
 if(!Mode->TownWatchState)
 {
  Mode->TownWatchState=MakeShared<FTownCombatState>();
  FTimerHandle Handle;
  Mode->GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Mode,
    [Mode](){Recover(Mode);}),1.f,true);
 }
 return *Mode->TownWatchState;
}

static void LoadHP(FResident& R,float Value,double Now)
{
 const float Maximum=TownWatch::MaxHP(R.Guard);
 R.HP=FMath::IsFinite(Value)?FMath::Clamp(Value,0.f,Maximum):Maximum;
 R.Wake=R.HP<=0.f?Now+TownWatch::RecoverTime:0.;
 R.Alert={};
 R.Placed=false;
 R.Sight=false;
 R.Speed=R.Stuck=0.;
 Conscious(R,R.HP>0.f);
}

void Register(AActor* Person,const FString& Caption,bool Guard,bool Sentry)
{
 auto* Mode=Person?Person->GetWorld()->GetAuthGameMode<ACryptGameMode>():nullptr;
 if(!Mode)return;
 auto& Data=Ensure(Mode);
 auto& R=Data.People.FindOrAdd(Caption);
 if(R.Actor.Get()==Person)return;
 const bool First=R.Actor.IsExplicitlyNull();
 const float HP=First?TownWatch::MaxHP(Guard):R.HP;
 const double Wake=R.Wake;
 Data.Names.Remove(R.Actor);
 R=FResident{};
 R.Actor=Person;
 R.Guard=Guard; R.Sentry=Sentry;
 R.Side=(GetTypeHash(Caption)&1u)?1:-1;
 Data.Names.Add(R.Actor,Caption);
 float Value=HP;
 const bool Loaded=Data.Unloaded.RemoveAndCopyValue(Caption,Value);
 LoadHP(R,Value,Person->GetWorld()->GetTimeSeconds());
 if(!Loaded && Wake>0.)R.Wake=Wake;
}

void Save(ACryptGameMode* Mode,UCryptSaveGame* Slot)
{
 auto* Data=State(Mode);
 if(!Data || !Slot)return;
 Slot->ResidentHealth=Data->Unloaded;
 for(const auto& Pair:Data->People)
  if(Pair.Value.HP<TownWatch::MaxHP(Pair.Value.Guard))
   Slot->ResidentHealth.Add(Pair.Key,Pair.Value.HP);
}

void Restore(ACryptGameMode* Mode,const UCryptSaveGame* Slot)
{
 if(!Mode || !Slot)return;
 auto& Data=Ensure(Mode);
 Data.Unloaded=Slot->ResidentHealth;
 Data.LastNotice=-10.;
 for(auto& Pair:Data.People)
 {
  auto& R=Pair.Value;
  float Value=TownWatch::MaxHP(R.Guard);
  Data.Unloaded.RemoveAndCopyValue(Pair.Key,Value);
  LoadHP(R,Value,Mode->GetWorld()->GetTimeSeconds());
 }
}

float Health(AActor* Person)
{
 const auto* R=Find(Person);
 return R?R->HP:0.f;
}

bool Stats(AActor* Person,float& HP,float& Maximum,float& Armor,FString& DutyText)
{
 auto* R=Find(Person);
 if(!R || R->HP<=0.f)return false;
 Maximum=TownWatch::MaxHP(R->Guard);
 Armor=TownWatch::Armor(R->Guard);
 HP=R->HP;
 DutyText.Reset();
 if(R->Alert.duty==Duty::Investigate) DutyText=TEXT("   Investigating");
 if(R->Alert.duty==Duty::Fight) DutyText=TEXT("   Hostile");
 return true;
}

static FVector Chest(const FResident& R)
{
 if(R.Guard && R.Placed)return R.Feet+FVector(0,0,102.);
 const auto* Person=R.Actor.Get();
 // Use the body, not the bound of a prop held far away or a floating label.
 if(const auto* Root=Cast<UPrimitiveComponent>(Person->GetRootComponent()))
  return Root->Bounds.Origin+FVector(0,0,Root->Bounds.BoxExtent.Z*.14);
 FVector C,E;
 Person->GetActorBounds(false,C,E);
 return C+FVector(0,0,E.Z*.14);
}

static bool Clear(ACryptHero* Hero,AActor* Person,FVector From,FVector To)
{
 FCollisionQueryParams Q(SCENE_QUERY_STAT(TownSight),false,Hero);
 Q.AddIgnoredActor(Person);
 return !Hero->GetWorld()->LineTraceTestByChannel(From,To,ECC_Visibility,Q);
}

static bool Eligible(const FResident& R)
{
 return R.HP>0.f && R.Actor.IsValid() && !R.Actor->IsHidden();
}

static bool CanHit(ACryptHero* Hero)
{
 return Hero && !Hero->IsCoopGuest() && Hero->GetHealth()>0.f && !Hero->IsActorBeingDestroyed();
}

static void Dispatch(ACryptHero* Hero,FTownCombatState& Data,FResident& Victim,FVector Scene,double Now)
{
 struct FCall { FResident* Watch; double Distance; };
 TArray<FCall,TInlineAllocator<16>> Calls;
 bool Fight=Victim.Guard;
 for(auto& Pair:Data.People)
 {
  auto& R=Pair.Value;
  if(!R.Guard || !Eligible(R) || !R.Placed || &R==&Victim)continue;
  // Gate sentries can cover an attack on their post but never walk off it.
  if(R.Sentry && !Victim.Guard)continue;
  const FVector Delta=Chest(R)-Scene;
  if(!TownWatch::Nearby(Delta.SizeSquared2D(),R.Sentry||Victim.Sentry?0.:Delta.Z))continue;
  if(!Fight && R.Alert.duty==Duty::Investigate && R.Alert.Escalates(Now,false,
    Clear(Hero,R.Actor.Get(),Chest(R),Scene) &&
    Clear(Hero,R.Actor.Get(),Chest(R),Hero->GetActorLocation()))) Fight=true;
  Calls.Add(FCall{&R,Delta.SizeSquared()});
 }
 Calls.Sort([](const FCall& A,const FCall& B){return A.Distance<B.Distance;});
 const auto Send=[&](FResident& R)
 {
  if(!Fight && R.Alert.duty==Duty::Fight)return;
  if(R.Alert.duty==Duty::Patrol || R.Alert.duty==Duty::Return)R.Post=R.Feet;
  R.Alert.Alert(Now,Fight);
  R.Goal=Scene;
  R.SightAt=0.;
  R.Clock=Now;
  R.Stuck=0.;
 };
 if(Victim.Guard && Victim.HP>0.f) Send(Victim);
 const int32 Count=FMath::Min(Calls.Num(),int32(TownWatch::Responders));
 for(int32 I=0;I<Count;++I) Send(*Calls[I].Watch);
 if(Count==0 && (!Victim.Guard || Victim.HP<=0.f))return;
 if(Now-Data.LastNotice>=1. || (Fight && Now>Data.LastNotice))
 {
  Data.LastNotice=Now;
  Hero->WatchNotice(Fight?(Count>0?TEXT("Guard: To arms! Watch, to me!"):TEXT("Guard: Defend yourself!")):
     TEXT("The town watch is coming to investigate."));
 }
}

bool Hurt(ACryptHero* Hero,AActor* Person,float Power,ECryptDamage Kind)
{
 if(!CanHit(Hero) || !Person || Hero->GetWorld()!=Person->GetWorld() || !FMath::IsFinite(Power) || Power<=0.f)return false;
 auto* Data=State(Hero);
 auto* R=Find(Person);
 if(!Data || !R || !Eligible(*R))return false;
 const double Now=Hero->GetWorld()->GetTimeSeconds();
 const FVector Scene=Chest(*R);
 const float Taken=FMath::Min(R->HP,CryptCombat::Damage(Power,TownWatch::Armor(R->Guard),Kind));
 R->HP-=Taken;
 const FString& Label=Data->Names.FindChecked(R->Actor);
 Hero->SecretNotice(FString::Printf(TEXT("%s took %d damage (%d HP)."),*Label,FMath::CeilToInt(Taken),FMath::CeilToInt(R->HP)));
 Dispatch(Hero,*Data,*R,Scene,Now);
 if(R->HP<=0.f)
 {
  R->Alert={};
  R->Wake=Now+TownWatch::RecoverTime;
  Conscious(*R,false);
 }
 return true;
}

bool Strike(ACryptHero* Hero,FVector Start,FVector Direction,double Reach,double MinCos,float Power,ECryptDamage Kind,bool bAll)
{
 auto* Data=State(Hero);
 if(!Data || !CanHit(Hero) || Reach<=0.)return false;
 AActor* Nearest=nullptr;
 double Best=Reach*Reach;
 bool Any=false;
 Direction.Normalize();
 for(auto& Pair:Data->People)
 {
  auto& R=Pair.Value;
  if(!Eligible(R))continue;
  const FVector Aim=Chest(R),Offset=Aim-Start;
  const double D=Offset.SizeSquared();
  if(D>Best || FVector::DotProduct(Direction,Offset.GetSafeNormal())<MinCos ||
     !Clear(Hero,R.Actor.Get(),Start,Aim))continue;
  if(bAll) Any|=Hurt(Hero,R.Actor.Get(),Power,Kind);
  else {Nearest=R.Actor.Get();Best=D;}
 }
 return bAll?Any:Nearest && Hurt(Hero,Nearest,Power,Kind);
}

AActor* ArrowTarget(ACryptHero* Hero,FVector Start,FVector End,FVector& Impact)
{
 auto* Data=State(Hero);
 if(!Data || !CanHit(Hero))return nullptr;
 const FVector Ray=End-Start;
 const double Range=Ray.Size();
 if(Range<1.)return nullptr;
 const FVector Unit=Ray/Range;
 double Best=Range;
 AActor* Target=nullptr;
 for(auto& Pair:Data->People)
 {
  auto& R=Pair.Value;
  if(!Eligible(R))continue;
  const FVector C=Chest(R);
  // Walking meshes are intentionally non-blocking. Test a vertical body
  // capsule against the clipped arrow segment instead of changing physics.
  FVector P,Q;
  FMath::SegmentDistToSegmentSafe(Start,End,C-FVector(0,0,64),C+FVector(0,0,50),P,Q);
  const double Gap2=FVector::DistSquared(P,Q);
  if(Gap2>29.*29.)continue;
  const double T=FVector::DotProduct(P-Start,Unit);
  if(T<1. || T>=Best || !Clear(Hero,R.Actor.Get(),Start,Q))continue;
  Target=R.Actor.Get(); Best=T;
  Impact=P;
 }
 return Target;
}

void Blast(ACryptHero* Hero,FVector Center,double Radius,float Power)
{
 auto* Data=State(Hero);
 if(!Data || !CanHit(Hero) || Radius<=0.)return;
 const FVector Source=Center+FVector(0,0,12);
 for(auto& Pair:Data->People)
 {
  auto& R=Pair.Value;
  if(!Eligible(R))continue;
  const FVector Target=Chest(R);
  const double Range=FVector::Distance(Source,Target);
  if(Range>=Radius || !Clear(Hero,R.Actor.Get(),Source,Target))continue;
  Hurt(Hero,R.Actor.Get(),Power*float(1.-Range/Radius),ECryptDamage::Fire);
 }
}

// The game already supplies walk cycles and per-rig sole offsets. Temporarily
// steer those same actors, then intercept the live route on the way back.
static bool Advance(ACryptHero* Hero,FResident& R,FVector Toward,double Distance)
{
 auto* World=Hero->GetWorld();
 FCollisionQueryParams Q(SCENE_QUERY_STAT(TownWatchMove),false,Hero);
 Q.AddIgnoredActor(R.Actor.Get());
 const FVector Up(0,0,88);
 const auto Shape=FCollisionShape::MakeCapsule(24.f,68.f);
 for(double Angle:{0.,48.,-48.,85.,-85.})
 {
  const FVector Dir=Toward.RotateAngleAxis(Angle*R.Side,FVector::UpVector);
  FVector Next=R.Feet+Dir*Distance;
  const FVector Ahead=R.Feet+Dir*(Distance+7.);
  if(World->SweepTestByChannel(R.Feet+Up,Ahead+Up,FQuat::Identity,ECC_Visibility,Shape,Q))continue;
  FHitResult Floor;
  if(!World->LineTraceSingleByChannel(Floor,Next+FVector(0,0,38),Next-FVector(0,0,48),ECC_Visibility,Q) ||
     Floor.ImpactNormal.Z<.67 || FMath::Abs(Floor.ImpactPoint.Z-R.Feet.Z)>32.) continue;
  Next.Z=Floor.ImpactPoint.Z;
  R.Feet=Next;
  R.Yaw=Dir.Rotation().Yaw;
  R.Phase=FMath::Fmod(R.Phase+Distance/137.,1.);
  return true;
 }
 return false;
}

void Pose(AActor* Person,FVector& Feet,double& Heading,double& Cycle,double& Weight)
{
 auto* R=Find(Person);
 if(!R || !R->Guard || R->HP<=0.f)return;
 auto* World=Person->GetWorld();
 const double Now=World->GetTimeSeconds();
 auto& A=R->Alert;
 if(!R->Placed || A.duty==Duty::Patrol)
 {
  R->Feet=R->Post=Feet; R->Yaw=Heading; R->Phase=Cycle;
  R->Placed=true; R->Clock=Now;
  return;
 }
 const auto* PC=World->GetFirstPlayerController();
 auto* Hero=PC?Cast<ACryptHero>(PC->GetPawn()):nullptr;
 if(!Hero || Hero->IsCoopGuest()) {A={};return;}
 const double Dt=FMath::Clamp(Now-R->Clock,0.,.1);
 R->Clock=Now;
 const FVector Player=Hero->GetActorLocation();
 const FVector Delta=Player-Chest(*R);
 const double Range2=Delta.SizeSquared();
 if(Now>=R->SightAt || A.windup>0.)
 {
  R->Sight=Range2<TownWatch::sq(3100.) && !Hero->IsVeiled() &&
       Clear(Hero,Person,Chest(*R),Player);
  R->SightAt=Now+.15;
 }
 A.Update(Now,FVector::DistSquared2D(R->Post,R->Feet),R->Sight,Hero->GetHealth()>0.f &&
          Range2<TownWatch::sq(6800.) && !Hero->CoopMenu.IsOpen());
 if(A.duty==Duty::Fight && R->Sight)R->Goal=Player;
 if(A.duty==Duty::Investigate && !A.warned && R->Sight &&
    Range2<TownWatch::sq(680.) && FVector::DistSquared2D(R->Feet,R->Goal)<TownWatch::sq(460.))
 {
  A.warned=true;
  auto* Data=State(Person);
  if(Data && Now-Data->LastNotice>1.5)
  {
   Hero->WatchNotice(TEXT("Guard: Stand back! No more fighting."));
   Data->LastNotice=Now;
  }
 }
 const bool Returning=A.duty==Duty::Return;
 const FVector To=(Returning?Feet:R->Goal)-R->Feet;
 const double Gap=To.Size2D();
 if(Returning && (R->Sentry || Gap<21. ||
    (Range2>TownWatch::sq(4350.) && FVector::DistSquared2D(Feet,Player)>TownWatch::sq(4350.))))
 {
  A={}; R->Feet=Feet; R->Phase=Cycle; R->Yaw=Heading;
  return;
 }
 const bool Reached=TownWatch::InReach(Range2,Delta.Z,R->Sight,R->Sentry);
 const double Stop=Returning?8.:A.duty==Duty::Fight?116.:135.;
 const bool Moving=!R->Sentry && Gap>Stop && !(A.duty==Duty::Fight && Reached);
 R->Speed=0.;
 if(Moving && Dt>0.)
 {
  const double Travel=FMath::Min(Gap-Stop,Dt*(A.duty==Duty::Fight?350.:Returning?205.:285.));
  if(Advance(Hero,*R,To.GetSafeNormal2D(),Travel))
  {
   R->Speed=Travel/Dt;
   R->Stuck=0.;
  }
  else
  {
   R->Stuck+=Dt;
   if(R->Stuck>1.) {R->Side*=-1; R->Stuck=0.;}
  }
 }
 else if(A.duty==Duty::Investigate)
 {
  if(R->Sight && Range2<TownWatch::sq(680.))R->Yaw=Delta.Rotation().Yaw;
  else R->Yaw=To.Rotation().Yaw+FMath::Sin((Now-A.reported)*1.9)*65.;
 }
 else if(A.duty==Duty::Fight) R->Yaw=To.Rotation().Yaw;
 // Recheck visibility during the wind-up. Never hit across a newly closed door.
 if(A.Swing(Now,Reached && !Hero->bInventoryOpen && !Hero->IsSeated()))
 {
  if(R->Sentry) Hero->ShowSpell(Chest(*R),Player,ECryptDamage::Physical,FLinearColor(.9f,.68f,.3f));
  Hero->ReceiveCombatHit(R->Sentry?12.f:15.f,18.f,ECryptDamage::Physical);
 }
 Feet=R->Feet;
 Heading=R->Yaw;
 Cycle=R->Phase;
 Weight=FMath::Clamp(R->Speed/120.,0.,1.);
}
}
