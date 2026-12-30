#include "RedMaggie.h"

#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "CryptDungeons.h"
#include "CryptHero.h"
#include "CryptHeroAnimInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "RavenBody.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

ARedMaggie::ARedMaggie()
{
 PrimaryActorTick.TickInterval=1.f/30.f;
 // Keep the same visibility-channel hit volume as the other monsters. Allow
 // player movement through it so a dodge or retreat cannot trap either actor.
 Collision->InitSphereRadius(39.f);
 Collision->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
 Rig=CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RedMagpie"));
 Rig->SetupAttachment(Collision);
 Rig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Rig->SetCanEverAffectNavigation(false);
 Rig->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
 Rig->SetCullDistance(6500.f);
}

bool ARedMaggie::SetPerch(const FVector& TreeBase,UInstancedStaticMeshComponent* Leaves)
{
 const FString Path=TEXT("/Game/Characters/Enemies/RedMaggie/");
 auto* Model=LoadObject<USkeletalMesh>(nullptr,*(Path+TEXT("RedMaggie.RedMaggie")));
 Branches=LoadObject<USoundBase>(nullptr,*(Path+TEXT("Branches.Branches")));
 if(!Model || !Branches)return false;
 const TCHAR* Names[]={TEXT("Idle"),TEXT("Run"),TEXT("Attack"),TEXT("Perch"),TEXT("Drop"),
                       TEXT("Ambush"),TEXT("DodgeL"),TEXT("DodgeR"),TEXT("Climb")};
 static_assert(UE_ARRAY_COUNT(Names)==Maggie::Count);
 for(const TCHAR* Id:Names)
 {
  auto* Sequence=LoadObject<UAnimSequence>(nullptr,*(Path+Id+TEXT(".")+Id));
  if(!Sequence || Sequence->GetPlayLength()<=0.f)return false;
  Clips.Add(Sequence);
 }
 RavenFair::FBodyFit Fit;
 Fit.Measure(Model,168.);
 Rig->SetSkeletalMesh(Model);
 Rig->SetAnimInstanceClass(UCryptHeroAnimInstance::StaticClass());
 // The tip of the resting rapier extends below the soles in the bind pose.
 Rig->SetRelativeTransform(FTransform(Fit.Align,FVector(0,0,-88.5)-Fit.Sole,FVector(Fit.Scale)));
 RustleRange=NewObject<USoundAttenuation>(this);
 auto& Sound=RustleRange->Attenuation;
 Sound.bSpatialize=true;
 Sound.bAttenuate=true;
 Sound.AttenuationShape=EAttenuationShape::Sphere;
 Sound.AttenuationShapeExtents=FVector(410.,0.,0.);
 Sound.FalloffDistance=1200.f;
 if(Leaves && Leaves->GetInstanceTransform(0,Still[0]) && Leaves->GetInstanceTransform(1,Still[1]))
  Sprays=Leaves;

 Tree=TreeBase;
 SaveId=200; // Road raiders use 0..2, ruins 100..104 and dungeons 1000+.
 Profile={TEXT("Red Maggie"),74.f,90.f,0.f,25.f,3.f,12.f,1.1f,1.f,418.f,
          ECryptDamage::Physical,FLinearColor(.40f,.025f,.018f)};
 Health=Profile.Health;
 Stamina=Profile.Stamina;
 ApplyPose();
 return true;
}

bool ARedMaggie::CanBeTargeted() const
{
 return Super::CanBeTargeted() && (bCoopReplica || !Encounter.hidden());
}

Maggie::Target ARedMaggie::Observe(const ACryptHero* Player) const
{
 const FVector P=Player->GetActorLocation(),V=Player->GetVelocity();
 Maggie::Target Result{{P.X-Tree.X,P.Y-Tree.Y},{V.X,V.Y},false,RootTime>0.f,AttackTimer>0.f};
 if(Player->IsVeiled() || Player->GetHealth()<=0.f || Result.at.length()>1100.)return Result;
 if(FMath::Abs(P.Z-CryptDungeons::GetGroundHeight(P.X,P.Y)-95.)>160.)return Result;
 FCollisionQueryParams Query;
 Query.AddIgnoredActor(this);
 Query.AddIgnoredActor(Player);
 Result.visible=!GetWorld()->LineTraceTestByChannel(GetActorLocation()+FVector(0,0,28),P,ECC_Visibility,Query);
 return Result;
}

bool ARedMaggie::TakeHit(float Rating,float Dexterity,ECryptDamage Element)
{
 // Only the host rolls a dodge or changes the encounter's state.
 auto* Hero=Cast<ACryptHero>(UGameplayStatics::GetPlayerPawn(this,0));
 if(Hero && Hero->IsCoopGuest())return Hero->CoopStrike(this,Rating,Dexterity,Element);
 if(bCoopReplica)return false;
 if(Element==ECryptDamage::Physical)
 {
  if(!CanBeTargeted())return false;
  if(Hero && Encounter.evadeHit(Observe(Hero),FMath::FRand()))return false;
 }
 // Burn and poison already applied before retreat keep ticking in the tree.
 return Super::TakeHit(Rating,Dexterity,Element);
}

void ARedMaggie::RestoreState(float SavedHealth,const FVector& Location)
{
 // Never reload a suspended jump or leave an unarmed enemy on the road.
 Super::RestoreState(SavedHealth,Location);
 if(Shake>0.f)MoveLeaves(0.f);
 Encounter=Maggie::Encounter{};
 Playing=INDEX_NONE;
 if(Health>0.f)ApplyPose();
}

void ARedMaggie::MoveLeaves(float Remaining)
{
 Shake=FMath::Max(Remaining,0.f);
 if(auto* Leaves=Sprays.Get())
  for(int32 I=0;I<2;++I)
  {
   const double Side=I?1.:-1.;
   const double Tilt=Shake*(16.+5.*FMath::Sin(42.*Shake+I));
   FTransform Pose=Still[I];
   Pose.SetRotation(FRotator(Side*Tilt,0,Side*Tilt).Quaternion()*Pose.GetRotation());
   Leaves->UpdateInstanceTransform(I,Pose,false,I==1,true);
  }
}

void ARedMaggie::ApplyPose(float Dt)
{
 const auto& E=Encounter;
 const double X=Tree.X+E.at.x,Y=Tree.Y+E.at.y;
 const double Ground=CryptDungeons::GetGroundHeight(X,Y);
 const double Floor=FMath::Lerp(Ground,Tree.Z,FMath::Clamp(E.z/Maggie::PerchHeight,0.,1.));
 SetActorLocationAndRotation(FVector(X,Y,Floor+85.+E.z),FRotator(0,E.yaw,0),false);
 SetActorEnableCollision(!E.hidden());
 SampleClip(int32(E.clip),float(E.phase()),Dt);
}

void ARedMaggie::ApplyCoopState(const FVector& At,float Yaw,float HP,bool bTargetable,int32 Clip,float Phase)
{
 if(!Clips.IsValidIndex(Clip) || !FMath::IsFinite(Phase) || Phase<0.f || Phase>1.f)return;
 Super::ApplyCoopState(At,Yaw,HP,bTargetable,Clip,Phase);
 if(!bCoopReplica || Health<=0.f)return;
 // Keep the exact host position, including mid-air drops and dodges.
 const double Now=GetWorld()->GetTimeSeconds();
 SampleClip(Clip,Phase,float(FMath::Clamp(Now-LastCoopPose,0.,.15)));
 LastCoopPose=Now;
}

void ARedMaggie::SampleClip(int32 Clip,float Phase,float Dt)
{
 auto* Anim=Clips[Clip].Get();
 // Use the existing native two-clip mixer so each landing, dodge and turn
 // blends smoothly. Resample by normalized phase after advancing the blend.
 const bool Loop=Clip==Maggie::Perched || Clip==Maggie::Run || Clip==Maggie::Idle;
 const float Position=Phase*Anim->GetPlayLength();
 if(auto* Mixer=Cast<UCryptHeroAnimInstance>(Rig->GetAnimInstance()))
 {
  if(Playing!=Clip)Mixer->SetClip(Anim,Loop,Position,Playing==INDEX_NONE?0.f:.105f);
  Mixer->Advance(Dt);
  Mixer->SetTime(Position);
 }
 else
 {
  if(Playing!=Clip)
  {
   Rig->PlayAnimation(Anim,Loop);
   Rig->SetPlayRate(0.f);
  }
  Rig->SetPosition(Position,false);
 }
 Playing=Clip;
}

void ARedMaggie::UpdateCombat(ACryptHero* Player,float Dt)
{
 if(!Player || Health<=0.f || Clips.Num()!=Maggie::Count)return;
 AttackTimer=FMath::Max(0.f,AttackTimer-Dt);
 if(Encounter.wait<=0. && Shake<=0.f && Encounter.mode==Maggie::Mode::Wait
    && FVector::DistSquared2D(Player->GetActorLocation(),Tree)>FMath::Square(6500.))return;
 const auto Target=Observe(Player);
 const auto Events=Encounter.update(Target,FMath::Min(.10,double(Dt)));
 if(Events.rustle)
 {
  MoveLeaves(.82f);
  UGameplayStatics::PlaySoundAtLocation(this,Branches,GetActorLocation(),
    Player->GetAudioSetting(0)*Player->GetAudioSetting(4),FMath::FRandRange(.94f,1.05f),0.f,RustleRange);
 }
 else if(Shake>0.f)MoveLeaves(Shake-Dt);
 ApplyPose(Dt);
 if(Events.hit && FMath::Abs(GetActorLocation().Z-Player->GetActorLocation().Z)<=140.)
 {
  Player->NoticeEnemy(this);
  Player->ReceiveCombatHit(Profile.Weapon,Profile.Dexterity,ECryptDamage::Physical);
 }
}
