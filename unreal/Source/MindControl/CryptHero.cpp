#include "CryptHero.h"
#include "GuildHall.h"
#include "CryptGameMode.h"
#include "GatheringWorld.h"
#include "SpellCastVisual.h"
#include "SkillAnimation.h"
#include "SkillBook.h"
#include "GrimoireLayout.h"
#include "StagInn.h"
#include "Engine/TargetPoint.h"
#include "GildedCrownService.h"
#include "CryptAbilities.h"
#include "ProceduralMeshComponent.h"
#include "CryptHeroAnimInstance.h"
#include "CryptPrecisionControls.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "CryptMonster.h"
#include "TownCombat.h"
#include "CryptDungeons.h"
#include "PassagePlan.h"
#include "RavenPrisonPlan.h"
#include "RavenCavePlan.h"
#include "PassageBlast.h"
#include "CryptWorldLayout.h"
#include "FleetPlan.h"
#include "RavenshollowBanks.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Misc/CoreDelegates.h"
#include "TimerManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CryptTownActor.h"
#include "CryptSaveGame.h"
#include "CryptHudLayout.h"
#include "TravelMapLayout.h"
#include "Misc/App.h"
#include "HAL/PlatformTime.h"
#include "FrontierTownPlan.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Animation/AnimSingleNodeInstance.h"
namespace
{
 // Determine the actual imported inn's front from the open doorway, so GLB axis
 // conversions cannot put the new player on the wrong side of the upper floor.
 FVector FindInnBedroom(const ACryptHero* Hero)
 {
  const double Half=Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  const FVector Center(CryptWorld::InnX,CryptWorld::InnY,CryptWorld::InnGround);
  UWorld* World=Hero->GetWorld();
  if(!World) return CryptWorld::InnBedroom(Half);
  FCollisionQueryParams Query;
  Query.AddIgnoredActor(Hero);
  for(const FVector Front:{FVector(0,-1,0),FVector(0,1,0),FVector(-1,0,0),FVector(1,0,0)})
  {
   FHitResult Hit;
   const FVector Raise(0,0,110);
   if(World->LineTraceSingleByChannel(Hit,Center+Front*1100+Raise,Center+Front*440+Raise,ECC_Visibility,Query))
    continue;
   const FVector Side(-Front.Y,Front.X,0);
   // Check the way out of room III, too. Depending on the imported axes
   // the opposite offset points at the jamb between rooms III and IV.
   for(double Across:{-125.,125.})
   {
    const FVector Room=Center-Front*205+Side*Across;
    const FVector A=Room+FVector(0,0,450);
    const FVector Margin=Side*(Hero->GetCapsuleComponent()->GetScaledCapsuleRadius()+4.);
    if(World->LineTraceTestByChannel(A-Margin,A-Margin+Front*175,ECC_Visibility,Query) ||
       World->LineTraceTestByChannel(A+Margin,A+Margin+Front*175,ECC_Visibility,Query)) continue;
    if(World->LineTraceSingleByChannel(Hit,Room+FVector(0,0,420),Room+FVector(0,0,310),ECC_Visibility,Query)
       && Hit.ImpactNormal.Z>.7)
     return FVector(Room.X,Room.Y,Hit.ImpactPoint.Z+Half+4);
   }
  }
  return CryptWorld::InnBedroom(Half);
 }
 bool ClearHeroCapsule(const ACryptHero* Hero,const FVector& P)
 {
  if(!Hero || !Hero->GetWorld() || P.ContainsNaN()) return false;
  const auto* Capsule=Hero->GetCapsuleComponent();
  FCollisionQueryParams Query(SCENE_QUERY_STAT(HeroSpawnClearance),false,Hero);
  const FCollisionShape Shape=FCollisionShape::MakeCapsule(FMath::Max(1.f,Capsule->GetScaledCapsuleRadius()-2.f),FMath::Max(1.f,Capsule->GetScaledCapsuleHalfHeight()-3.f));
  return !Hero->GetWorld()->OverlapBlockingTestByProfile(P,FQuat::Identity,Capsule->GetCollisionProfileName(),Shape,Query);
 }
 FVector SafeInnSpawn(const ACryptHero* Hero)
 {
  const FVector Bedroom=FindInnBedroom(Hero);
  if(ClearHeroCapsule(Hero,Bedroom)) return Bedroom;
  const double Half=Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  const FVector Center(CryptWorld::InnX,CryptWorld::InnY,CryptWorld::InnGround);
  FCollisionQueryParams Query(SCENE_QUERY_STAT(HeroSpawnFloor),false,Hero);
  for(const FVector Direction:{FVector(0,-1,0),FVector(0,1,0),FVector(-1,0,0),FVector(1,0,0)})
   for(const double Distance:{1100.,1500.,1900.})
   {
    const FVector Point=Center+Direction*Distance;
    FHitResult Hit;
    if(Hero->GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,250),Point-FVector(0,0,250),ECC_Visibility,Query) && Hit.ImpactNormal.Z>.7)
    {
     const FVector Candidate=Hit.ImpactPoint+FVector(0,0,Half+5);
     if(ClearHeroCapsule(Hero,Candidate)) return Candidate;
    }
   }
  return Bedroom;
 }
 int32 GearGrade(int32 Id) { return Id>=0?1+Id/256:0; }
 int32 CompletedDungeonCount(uint32 Mask)
 {
  int32 Count=0;
  for(;Mask;Mask&=Mask-1) ++Count;
  return Count;
 }
 bool CombatVisible(const AActor* From,const AActor* To)
 {
  if(const auto* Foe=Cast<ACryptMonster>(To);Foe && !Foe->CanBeTargeted())return false;
  FCollisionQueryParams Query;
  Query.AddIgnoredActor(From);
  Query.AddIgnoredActor(To);
  return !From->GetWorld()->LineTraceTestByChannel(From->GetActorLocation(),To->GetActorLocation(),ECC_Visibility,Query);
 }
}

ACryptHero::ACryptHero()
{
 PrimaryActorTick.bCanEverTick = true;
 GetCharacterMovement()->MaxWalkSpeed = 520;
 GetCharacterMovement()->MinAnalogWalkSpeed = 0.f;
 GetCharacterMovement()->MaxAcceleration = 1550.f;
 GetCharacterMovement()->GroundFriction = 8.f;
 GetCharacterMovement()->bUseSeparateBrakingFriction = true;
 GetCharacterMovement()->BrakingFriction = 4.5f;
 GetCharacterMovement()->BrakingFrictionFactor = 1.f;
 GetCharacterMovement()->BrakingDecelerationWalking = 1650.f;
 GetCharacterMovement()->MaxStepHeight = 45.f;
 GetCharacterMovement()->SetWalkableFloorAngle(48.f);
 GetCharacterMovement()->JumpZVelocity = 650;
 GetCharacterMovement()->AirControl = .65f;
 // Character movement turns the mesh. TravelView eases the camera behind it.
 bUseControllerRotationYaw = false;
 GetCharacterMovement()->bOrientRotationToMovement = true;
 GetCharacterMovement()->RotationRate = FRotator(0.f,540.f,0.f);
 CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
 CameraBoom->SetupAttachment(RootComponent);
 CameraBoom->TargetArmLength = 380;
 CameraBoom->bDoCollisionTest = true;
 CameraBoom->bUsePawnControlRotation = true;
 FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
 FollowCamera->SetupAttachment(CameraBoom);
 // Prefer the future photorealistic Ocean Serenity heroine, then the legacy rig.
 static ConstructorHelpers::FObjectFinder<USkeletalMesh> HeroineMesh(TEXT("/Game/Characters/OceanSerenityHeroine/OceanSerenityHeroine.OceanSerenityHeroine"));
 static ConstructorHelpers::FObjectFinder<USkeletalMesh> OceanMesh(TEXT("/Game/Characters/OceanSerenity/OceanSerenity.OceanSerenity"));
 // Load the licensed Countess mesh if its Fab content has been installed locally.
 static ConstructorHelpers::FObjectFinder<USkeletalMesh> CountessMesh(TEXT("/Game/ParagonCountess/Characters/Heroes/Countess/Meshes/Countess.Countess"));
 const bool bHasHeroine = HeroineMesh.Succeeded();
 const bool bHasOcean = bHasHeroine || OceanMesh.Succeeded();
 const bool bHasCountess = !bHasOcean && CountessMesh.Succeeded();
 if(bHasOcean)
 {
  GetMesh()->SetSkeletalMesh(bHasHeroine ? HeroineMesh.Object : OceanMesh.Object);
  UE_LOG(LogTemp,Warning,TEXT("MindControl heroine mesh source: %s"),bHasHeroine ? TEXT("OceanSerenityHeroine") : TEXT("legacy OceanSerenity"));
  // Blender rig is grounded at its feet, unlike the usual UE mannequin
  // whose mesh origin is at capsule center. Keep Ocean at capsule base
  // and allow a little clearance above the floor.
  GetMesh()->SetRelativeLocation(FVector(0,0,-75));
  // The image-based rig is already Z-up after import. Align its facing with the pawn.
  GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
  const float MeshHeight = GetMesh()->GetSkeletalMeshAsset()->GetBounds().BoxExtent.Z * 2.f;
  if (MeshHeight > KINDA_SMALL_NUMBER)
  {
   const float CapsuleHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() * 2.f;
   GetMesh()->SetRelativeScale3D(FVector(CapsuleHeight / MeshHeight));
  }
  static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Idle.OceanSerenityOcean_Idle"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Walk.OceanSerenityOcean_Walk"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Run.OceanSerenityOcean_Run"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> JumpAnim(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Jump.OceanSerenityOcean_Jump"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> AttackAnim(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Attack.OceanSerenityOcean_Attack"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> CastMotion(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Cast.OceanSerenityOcean_Cast"));
  OceanCast=CastMotion.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> CastAuraMotion(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_CastAura.OceanSerenityOcean_CastAura"));
  OceanCastAura=CastAuraMotion.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> CastLeapMotion(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_CastLeap.OceanSerenityOcean_CastLeap"));
  OceanCastLeap=CastLeapMotion.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkCastMotion(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_WalkCast.OceanSerenityOcean_WalkCast"));
  OceanWalkCast=WalkCastMotion.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> RunCastMotion(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_RunCast.OceanSerenityOcean_RunCast"));
  OceanRunCast=RunCastMotion.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> SpinAnim(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Spin.OceanSerenityOcean_Spin"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkDiagonal(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_WalkDiagonal.OceanSerenityOcean_WalkDiagonal"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> RunDiagonal(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_RunDiagonal.OceanSerenityOcean_RunDiagonal"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> Swim(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Swim.OceanSerenityOcean_Swim"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> TreadWater(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_TreadWater.OceanSerenityOcean_TreadWater"));
  OceanSwim=Swim.Object; OceanTreadWater=TreadWater.Object;
  OceanIdle=Idle.Object; OceanWalk=Walk.Object; OceanRun=Run.Object;
  OceanWalkDiagonal=WalkDiagonal.Object; OceanRunDiagonal=RunDiagonal.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> SwordThrust(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_SwordThrust.OceanSerenityOcean_SwordThrust"));
   static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkSwordThrust(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_WalkSwordThrust.OceanSerenityOcean_WalkSwordThrust"));
   static ConstructorHelpers::FObjectFinder<UAnimSequence> RunSwordThrust(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_RunSwordThrust.OceanSerenityOcean_RunSwordThrust"));
   OceanSwordThrust=SwordThrust.Object; OceanWalkSwordThrust=WalkSwordThrust.Object; OceanRunSwordThrust=RunSwordThrust.Object;
   static ConstructorHelpers::FObjectFinder<UAnimSequence> SwordAttack(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_SwordAttack.OceanSerenityOcean_SwordAttack"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkSwordAttack(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_WalkSwordAttack.OceanSerenityOcean_WalkSwordAttack"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> RunSwordAttack(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_RunSwordAttack.OceanSerenityOcean_RunSwordAttack"));
  OceanSwordAttack=SwordAttack.Object; OceanWalkSwordAttack=WalkSwordAttack.Object; OceanRunSwordAttack=RunSwordAttack.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> SwordAttack2(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_SwordAttack2.OceanSerenityOcean_SwordAttack2"));
  OceanSwordAttack2=SwordAttack2.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> SwordAttack3(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_SwordAttack3.OceanSerenityOcean_SwordAttack3"));
  OceanSwordAttack3=SwordAttack3.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkSwordAttack2(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_WalkSwordAttack2.OceanSerenityOcean_WalkSwordAttack2"));
  OceanWalkSwordAttack2=WalkSwordAttack2.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkSwordAttack3(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_WalkSwordAttack3.OceanSerenityOcean_WalkSwordAttack3"));
  OceanWalkSwordAttack3=WalkSwordAttack3.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> RunSwordAttack2(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_RunSwordAttack2.OceanSerenityOcean_RunSwordAttack2"));
  OceanRunSwordAttack2=RunSwordAttack2.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> RunSwordAttack3(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_RunSwordAttack3.OceanSerenityOcean_RunSwordAttack3"));
  OceanRunSwordAttack3=RunSwordAttack3.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkAttack(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_WalkAttack.OceanSerenityOcean_WalkAttack"));
  static ConstructorHelpers::FObjectFinder<UAnimSequence> RunAttack(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_RunAttack.OceanSerenityOcean_RunAttack"));
  OceanWalkAttack=WalkAttack.Object; OceanRunAttack=RunAttack.Object;
  OceanJump=JumpAnim.Object; OceanAttack=AttackAnim.Object; OceanSpin=SpinAnim.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> PokerSit(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_PokerSit.OceanSerenityOcean_PokerSit"));
  OceanPokerSit=PokerSit.Object;
  static ConstructorHelpers::FObjectFinder<UAnimSequence> SleepClip(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Sleep.OceanSerenityOcean_Sleep"));
  OceanSleep=SleepClip.Object;
  // Start the relaxed idle immediately; never leave the mesh in FBX reference pose.
  if (OceanIdle)
  {
   GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
   GetMesh()->PlayAnimation(OceanIdle,true);
   ActiveOceanAnimation=OceanIdle;
  }
  else
  {
   UE_LOG(LogTemp,Error,TEXT("Ocean Serenity idle animation missing: /Game/Characters/OceanSerenity/Ocean_Idle"));
  }
  UE_LOG(LogTemp,Warning,TEXT("Ocean Serenity clips loaded: idle=%d walk=%d run=%d jump=%d attack=%d spin=%d"),
   OceanIdle!=nullptr,OceanWalk!=nullptr,OceanRun!=nullptr,OceanJump!=nullptr,OceanAttack!=nullptr,OceanSpin!=nullptr);
 }
 if(bHasCountess)
 {
  GetMesh()->SetSkeletalMesh(CountessMesh.Object);
  GetMesh()->SetRelativeLocation(FVector(0,0,-90));
  GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
 }
 // Keep the fallback silhouette when the Fab pack is absent.
 UStaticMeshComponent* Torso=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeroTorso"));
 Torso->SetupAttachment(RootComponent);
 Torso->SetRelativeLocation(FVector(0,0,-12));
 Torso->SetRelativeScale3D(FVector(.53f,.40f,1.22f));
 UStaticMeshComponent* Head=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeroHead"));
 Head->SetupAttachment(RootComponent);
 Head->SetRelativeLocation(FVector(0,0,95));
 Head->SetRelativeScale3D(FVector(.36f,.36f,.39f));
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 if(Sphere.Succeeded()) { Torso->SetStaticMesh(Sphere.Object); Head->SetStaticMesh(Sphere.Object); }
 Torso->SetVisibility(!bHasOcean && !bHasCountess);
 Head->SetVisibility(!bHasOcean && !bHasCountess);
 // Temporary stylized female silhouette with long hair until a licensed skeletal mesh is imported.
 UStaticMeshComponent* Hair=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeroLongHair"));
 Hair->SetupAttachment(RootComponent);
 Hair->SetRelativeLocation(FVector(-19,0,68));
 Hair->SetRelativeScale3D(FVector(.35f,.48f,.80f));
 if(Sphere.Succeeded()) Hair->SetStaticMesh(Sphere.Object);
 Hair->SetVisibility(!bHasOcean && !bHasCountess);
 SwordVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SwordVisual"));
 SwordVisual->SetupAttachment(GetMesh(), TEXT("hand_rSocket"));
 SwordVisual->SetRelativeScale3D(FVector(.08f,.08f,1.0f));
 SwordVisual->SetVisibility(false);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(Cube.Succeeded()) SwordVisual->SetStaticMesh(Cube.Object);
 SwordVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 SwordBlade=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("VisibleSwordBlade"));
 SwordBlade->SetupAttachment(GetRootComponent());
 SwordBlade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 SwordBlade->SetVisibility(false);
 WeaponHead=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponHead"));
 WeaponGrip=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponGrip"));
 for(UStaticMeshComponent* Part : {WeaponHead,WeaponGrip})
 {
  Part->SetupAttachment(GetMesh(),TEXT("hand_rSocket"));
  Part->SetStaticMesh(Cube.Object);
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetVisibility(false);
 }
}
void ACryptHero::BeginPlay()
{
 Super::BeginPlay();
#if PLATFORM_ANDROID && UE_BUILD_DEVELOPMENT
 if(GConfig) GConfig->GetBool(TEXT("MindControl.SkillTrial"),TEXT("Enabled"),bSkillTrialAvailable,GGameIni);
 bSkillTrial=bSkillTrialAvailable;
#endif
 if(GConfig)
 {
  GConfig->GetFloat(TEXT("MindControl.Audio"),TEXT("MusicVolume"),MusicVolume,GGameUserSettingsIni);
  GConfig->GetFloat(TEXT("MindControl.Audio"),TEXT("EffectsVolume"),EffectsVolume,GGameUserSettingsIni);
  const TCHAR* Keys[]={TEXT("MasterVolume"),TEXT("BattleVolume"),TEXT("FootstepVolume"),TEXT("SwimmingVolume")};
  float* Values[]={&MasterVolume,&BattleVolume,&FootstepVolume,&SwimmingVolume};
  for(int32 I=0;I<4;++I) { GConfig->GetFloat(TEXT("MindControl.Audio"),Keys[I],*Values[I],GGameUserSettingsIni); *Values[I]=FMath::Clamp(*Values[I],0.f,1.f); }
 }
 MusicVolume=FMath::Clamp(MusicVolume,0.f,1.f);
 EffectsVolume=FMath::Clamp(EffectsVolume,0.f,1.f);
 if(!bCoopProxy)LoadRealm();
 BattleMusic=LoadObject<USoundBase>(nullptr,TEXT("/Game/Environment/MindControl/Audio/FantasyBattle.FantasyBattle"));
 FantasyMusic=LoadObject<USoundBase>(nullptr,TEXT("/Game/Environment/MindControl/Audio/FantasyExploration.FantasyExploration"));
 FootstepSound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Environment/MindControl/Audio/Footstep.Footstep"));
 SwimSound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Environment/MindControl/Audio/SwimStroke.SwimStroke"));
 PunchSound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Environment/MindControl/Audio/Punch.Punch"));
 SwordSound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Environment/MindControl/Audio/SwordSwing.SwordSwing"));

 GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 for(const FName Candidate : {FName(TEXT("hand_R")),FName(TEXT("RightHand")),FName(TEXT("mixamorig:RightHand")),FName(TEXT("hand_rSocket")),FName(TEXT("wrist_R")),FName(TEXT("r_hand")),FName(TEXT("Hand.R"))})
 {
  if(!GetMesh()->DoesSocketExist(Candidate)) continue;
  GripBone=Candidate;
  break;
 }
 BuildSwordBlade();
 UE_LOG(LogTemp,Warning,TEXT("MindControl sword grip socket: %s"),*GripBone.ToString());
 for(UStaticMeshComponent* Part : {SwordVisual,WeaponHead,WeaponGrip})
 {
  if(!GripBone.IsNone())
  {
   Part->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,GripBone);
   Part->SetAbsolute(false,false,true);
  }
  else
   Part->AttachToComponent(GetRootComponent(),FAttachmentTransformRules::SnapToTargetNotIncludingScale);
 }
 if (OceanIdle && GetMesh() && GetMesh()->GetSkeletalMeshAsset())
 {
  // Only activate the native mixer for a compatible imported skeleton.
  if(GetMesh()->GetSkeletalMeshAsset()->GetSkeleton()==OceanIdle->GetSkeleton())
   GetMesh()->SetAnimInstanceClass(UCryptHeroAnimInstance::StaticClass());
  StartOceanClip(OceanIdle,true,0.f,0.f);
  ActiveOceanAnimation=OceanIdle;
  UE_LOG(LogTemp,Warning,TEXT("OCEAN_ANIM: BeginPlay idle started on mesh %s"),*GetNameSafe(GetMesh()->GetSkeletalMeshAsset()));
 }
 else UE_LOG(LogTemp,Error,TEXT("OCEAN_ANIM: missing mesh or idle; mesh=%s idle=%d"),*GetNameSafe(GetMesh()->GetSkeletalMeshAsset()),OceanIdle!=nullptr);
 if(!bCoopProxy)SetActorLocation(CryptWorld::InnBedroom(GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),false,nullptr,ETeleportType::TeleportPhysics);
 // Align the lowest point of the imported mesh with the collision capsule base.
 // Imported FBX origins are not guaranteed to match Unreal mannequin origins.
 if (GetMesh() && GetMesh()->GetSkeletalMeshAsset())
 {
  GetMesh()->UpdateBounds();
  const FBoxSphereBounds MeshBounds = GetMesh()->Bounds;
  const float MeshBottom = MeshBounds.Origin.Z - MeshBounds.BoxExtent.Z;
  const float CapsuleBottom = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  const float Adjustment = CapsuleBottom - MeshBottom;
  if (FMath::IsFinite(Adjustment) && FMath::Abs(Adjustment) < 10000.f)
  {
   GetMesh()->AddWorldOffset(FVector(0,0,Adjustment));
  }
 }
 if(bCoopProxy)
 {
  SetActorEnableCollision(false);
  GetCharacterMovement()->DisableMovement();
  GetCharacterMovement()->SetComponentTickEnabled(false);
  CameraBoom->SetComponentTickEnabled(false);
  FollowCamera->Deactivate();
  return;
 }
 CoopOnline.Configure();
 // Restore only after the world and its quest/enemy actors have finished spawning.
 GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this]()
 {
  if(!IsLocallyControlled()) return;
  SetActorLocation(SafeInnSpawn(this),false,nullptr,ETeleportType::TeleportPhysics);
   if(auto* PC=Cast<APlayerController>(GetController())) { PC->SetViewTarget(this); PC->SetControlRotation(FRotator(-15.f,GetActorRotation().Yaw,0.f)); PC->SetVirtualJoystickVisibility(false); }
  if(UGameplayStatics::DoesSaveGameExist(TEXT("MindControl_Adventure"),0))
  {
   RestoreProgress();
   bProtectSave=!bHasAdventure;
  }
  bHeroReady=true;
  int32 SavedSlot=0;
  if(GConfig && GConfig->GetInt(TEXT("MindControl.Controls"),TEXT("SkillAttack"),SavedSlot,GGameUserSettingsIni))
   AttackSlot.restore(GetTraining(),SavedSlot);
  FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddWeakLambda(this,[this]()
  {
   CancelGamepad();
   Guns.reset();
   CancelSwordInput();
   EndBowAim(false);
   TravelView.reset();
   MoveAxes=FVector2D::ZeroVector;
   SailThrottle=HelmInput=SwimDepthInput=0.f;
   ConsumeMovementInputVector();
   SpellDrag.reset();
   SkillDrag.cancel();
   OrbitFinger=INDEX_NONE;
   MapGesture.interrupt(FPlatformTime::Seconds());
   if(IsLocallyControlled() && Health>0.f) SaveProgress();
  });
  FCoreDelegates::ApplicationWillDeactivateDelegate.AddWeakLambda(this,[this]()
  {
   CancelGamepad();
   Guns.reset();
   CancelSwordInput();
   EndBowAim(false);
   TravelView.reset();
   MoveAxes=FVector2D::ZeroVector;
   SailThrottle=HelmInput=SwimDepthInput=0.f;
   ConsumeMovementInputVector();
   SpellDrag.reset();
   SkillDrag.cancel();
   OrbitFinger=INDEX_NONE;
   MapGesture.interrupt(FPlatformTime::Seconds());
   if(IsLocallyControlled() && Health>0.f) SaveProgress();
  });
  FTimerHandle AutosaveTimer;
  GetWorldTimerManager().SetTimer(AutosaveTimer,FTimerDelegate::CreateWeakLambda(this,[this]()
  {
   if(IsLocallyControlled() && Health>0.f) SaveProgress();
  }),30.f,true);
 }));
}
void ACryptHero::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);
 if(bCoopProxy)
 {
  UpdateHorse(DeltaSeconds);
  if(auto* Mixer=Cast<UCryptHeroAnimInstance>(GetMesh()->GetAnimInstance()))Mixer->Advance(DeltaSeconds);
  UpdateGearVisuals(); UpdateTorch(); UpdateFlames(DeltaSeconds);
  return;
 }
 // The pause menu slows the world almost to a stop. The pointer does not.
 if(IsLocallyControlled() && !bLeaving)TickGamepad(bWorldHeld?float(FApp::GetDeltaTime()):DeltaSeconds);
 TickRealm();
 if(!TickCoop(DeltaSeconds)){Guns.reset();return;}
 if(GuildDesk!=INDEX_NONE && GuildHall::Nearest(GetActorLocation())!=GuildDesk)CloseGuild();
 // Wait until the session has actually started. A joining guest never
 // writes their local adventure, even when they picked a class first.
 if(bPendingClassSave && !bGuestSession && IsLocallyControlled() && Health>0.f &&
    GetCharacterMovement()->IsMovingOnGround())
 {
  bPendingClassSave=false;
  SaveProgress();
 }
 UpdateCannonballs(DeltaSeconds);
 if(IsSailing() && bGuestSession && !bInventoryOpen && !bSpellBookOpen && !bReagentShop && !bBowAiming && Health>0.f)
 {
  const int32 Bank=Guns.tick(DeltaSeconds,CannonReload(-1),CannonReload(1));
  if(Bank)FireBroadside(Bank);
 }
 else Guns.reset();
 TickUndercroft();
 const double MapNow=FPlatformTime::Seconds();
 if(IsSeated() || bInventoryOpen || bSpellBookOpen || bReagentShop || bBowAiming || IsPreviewingSkill())
  MapGesture.interrupt(MapNow);
 else MapGesture.advance(MapNow);
 if(IsPreviewingSkill())
 {
  SkillPreviewTime=FMath::Max(0.f,SkillPreviewTime-DeltaSeconds);
  if(!IsPreviewingSkill())
  {
   ShowSkillWeapon(INDEX_NONE);
   CameraBoom->SetRelativeRotation(FRotator::ZeroRotator);
   CameraBoom->SocketOffset=FVector::ZeroVector;
   CameraBoom->bUsePawnControlRotation=true;
  }
 }
 TickSpellcraft(DeltaSeconds);
 UpdateSwordInput();
 if(SkillStrike.active() && IsSeated())UpdateSkillStrike();
 if(IsSeated())TravelView.reset();
 if(Inn.busy()){TickInn(DeltaSeconds);return;}
 if(IsSeated())
 {
  if(auto* Anim=Cast<UCryptHeroAnimInstance>(GetMesh()->GetAnimInstance())) Anim->Advance(DeltaSeconds);
  if(bPokerOpen && !bDiceGame) TickPoker(DeltaSeconds);
  return;
 }
 if(!bHeardPubWelcome && IsLocallyControlled()) TryPubWelcome();
 UpdateSailing(DeltaSeconds);
 UpdateSternClimb(DeltaSeconds);
 if(!IsClimbingStern())UpdateSwimming(DeltaSeconds);
 UpdateHorse(DeltaSeconds);
 ApplyPrecisionMovement(DeltaSeconds);
 if(IsLocallyControlled())
 {
  USoundBase* DesiredMusic=(GetCombatEnemy() && BattleMusic)?BattleMusic:FantasyMusic;
  const float CurrentMusicVolume=MasterVolume*(DesiredMusic==BattleMusic?BattleVolume:MusicVolume);
  if(MusicPlayer && DesiredMusic && MusicPlayer->Sound!=DesiredMusic)
  {
   MusicPlayer->FadeOut(.45f,0.f);
   MusicPlayer=nullptr;
  }
  if(!MusicPlayer && DesiredMusic)
  {
   MusicPlayer=UGameplayStatics::SpawnSound2D(this,DesiredMusic,CurrentMusicVolume,1.f,0.f,nullptr,false,false);
   if(MusicPlayer) MusicPlayer->FadeIn(.45f,CurrentMusicVolume);
  }
  if(MusicPlayer) { MusicPlayer->SetVolumeMultiplier(CurrentMusicVolume); if(!MusicPlayer->IsPlaying() && CurrentMusicVolume>0.f) MusicPlayer->Play(); }
  StepAudioTime=FMath::Max(0.f,StepAudioTime-DeltaSeconds);
  const bool bSwimming=bSwimmingPool;
  const float AudioSpeed=GetVelocity().Size();
  // Driven gaits trigger their sounds from the animated footfall below.
  const bool bUseStepTimer=(!OceanIdle || OceanActionTime>0.f) && !MeleeMovement::isMove(MotionSkill);
  if(!IsRiding() && !IsSneakingAboard() && StepAudioTime<=0.f && AudioSpeed>20.f && (bSwimming || (bUseStepTimer && GetCharacterMovement()->IsMovingOnGround())))
  {
   if(USoundBase* StepSound=bSwimming?SwimSound:FootstepSound)
    UGameplayStatics::PlaySoundAtLocation(this,StepSound,GetActorLocation(),MasterVolume*(bSwimming?SwimmingVolume:FootstepVolume));
   StepAudioTime=bSwimming?.60f:FMath::Clamp(85.f/AudioSpeed,.25f,.65f);
  }
 }

 UpdateFlames(DeltaSeconds);
 UpdateChart();
 UpdateGearVisuals();
 UpdateTorch();
 AttackCooldown=FMath::Max(0.f,AttackCooldown-DeltaSeconds);
 HurtCooldown=FMath::Max(0.f,HurtCooldown-DeltaSeconds);
 SpellCooldown=FMath::Max(0.f,SpellCooldown-DeltaSeconds);
 RecoveryDelay=FMath::Max(0.f,RecoveryDelay-DeltaSeconds);
 if(RecoveryDelay<=0.f) Health=FMath::Min(100.f,Health+DeltaSeconds*4.f*(1.f+Bonus(CryptSkills::Id::Recovery))*(1.f+ClassBonus(HeroClasses::Trait::HealthRegen)));
 if(AttackCooldown<=0.f) Stamina=FMath::Min(100.f,Stamina+DeltaSeconds*19.f*(1.f+ClassBonus(HeroClasses::Trait::StaminaRegen)));
 if(SpellCooldown<=0.f) Mana=FMath::Min(75.f,Mana+DeltaSeconds*7.f*(1.f+ClassBonus(HeroClasses::Trait::ManaRegen)));
 UpdateStrike(DeltaSeconds);
 if(DialogueTime>0.f)
 {
  DialogueTime-=DeltaSeconds;
  if(DialogueTime<=0.f) Dialogue.Reset();
 }
 if (!OceanIdle || !GetMesh()) return;
 if (OceanActionTime > 0.f) OceanActionTime=FMath::Max(0.f,OceanActionTime-DeltaSeconds);
 auto IsGait=[this](const UAnimSequence* Sequence)
 {
  return Sequence && (Sequence==OceanWalk || Sequence==OceanRun ||
                      Sequence==OceanWalkDiagonal || Sequence==OceanRunDiagonal);
 };
 UAnimSequence* Desired=OceanIdle;
 const FVector Velocity=GetVelocity();
 const float Speed=Velocity.Size2D();
 auto* BlendAnim=Cast<UCryptHeroAnimInstance>(GetMesh()->GetAnimInstance());
 UAnimSequence* RunBlend=nullptr;
 float GaitWeight=0.f;
 bool bLoop=true;
 if(IsRiding())Desired=OceanIdle;
 else if(IsClimbingStern())Desired=OceanWalk?OceanWalk:OceanIdle;
 else if (bSwimmingPool && (OceanSwim || OceanTreadWater))
 {
  Desired=(FMath::Abs(SwimDepthInput)>.12f || Velocity.Size()>(ActiveOceanAnimation==OceanSwim?22.f:42.f))
   ?(OceanSwim?OceanSwim:OceanTreadWater):(OceanTreadWater?OceanTreadWater:OceanSwim);
 }
 else if (OceanActionTime > 0.f && ActiveOceanAnimation)
 {
  Desired=ActiveOceanAnimation;
  bLoop=false;
 }
 else if (GetCharacterMovement()->IsFalling() && OceanJump)
 {
  Desired=OceanJump;
  bLoop=false;
 }
 else
 {
  if (Speed > (IsGait(ActiveOceanAnimation)?5.f:10.f))
  {
   const FRotator CameraYaw(0.f,GetControlRotation().Yaw,0.f);
   const FVector LocalVelocity=CameraYaw.UnrotateVector(Velocity);
   const float DiagonalAmount=FMath::Min(FMath::Abs(LocalVelocity.X),FMath::Abs(LocalVelocity.Y))/Speed;
   const bool bWasDiagonal=ActiveOceanAnimation &&
     (ActiveOceanAnimation==OceanWalkDiagonal || ActiveOceanAnimation==OceanRunDiagonal);
   const bool bDiagonal=DiagonalAmount>(bWasDiagonal?.28f:.40f);
   const bool bWasRunning=ActiveOceanAnimation &&
     (ActiveOceanAnimation==OceanRun || ActiveOceanAnimation==OceanRunDiagonal);
   if(BlendAnim && OceanWalk && OceanRun)
   {
    Desired=bDiagonal && OceanWalkDiagonal?OceanWalkDiagonal:OceanWalk;
    RunBlend=bDiagonal && OceanRunDiagonal?OceanRunDiagonal:OceanRun;
    // Ease into the full stride over the upper stick range. Reaching full
    // extension at jogging speed would slow the legs mid-acceleration.
    const float T=FMath::Clamp((Speed-145.f)/(435.f-145.f),0.f,1.f);
    const float Weight=T*T*(3.f-2.f*T);
    GaitWeight=IsGait(ActiveOceanAnimation)
      ? FMath::Lerp(OceanRunMorph,Weight,1.f-FMath::Exp(-19.f*DeltaSeconds)) : Weight;
   }
   else if (Speed>(bWasRunning?165.f:195.f) && OceanRun)
    Desired=bDiagonal && OceanRunDiagonal?OceanRunDiagonal:OceanRun;
   else if (OceanWalk)
    Desired=bDiagonal && OceanWalkDiagonal?OceanWalkDiagonal:OceanWalk;
  }
 }
 if (ActiveOceanAnimation!=Desired)
 {
  float StridePhase=0.f;
  if (IsGait(ActiveOceanAnimation) && IsGait(Desired))
   StridePhase=OceanClipPosition()/FMath::Max(.01f,ActiveOceanAnimation->GetPlayLength());
  const bool bLanding=ActiveOceanAnimation==OceanJump && !GetCharacterMovement()->IsFalling() && !bSwimmingPool;
  if(bLanding && OceanJump)
  {
   // Finish the compression pose just after contact, then blend into the next stride.
   SetOceanClipRate(FMath::Max(0.f,OceanJump->GetPlayLength()-OceanClipPosition())/.075f);
  }
  if(Desired==OceanJump) OceanJumpPhase=0.f;
  const float BlendSeconds=Desired==OceanJump?.12f:bLanding?.24f:(IsGait(ActiveOceanAnimation)&&IsGait(Desired)?.20f:.19f);
  StartOceanClip(Desired,bLoop,StridePhase*Desired->GetPlayLength(),BlendSeconds);
  ActiveOceanAnimation=Desired;
 }
 if(BlendAnim) BlendAnim->SetGaitBlend(RunBlend,GaitWeight);
 const float TargetMorph=RunBlend?GaitWeight:(Desired==OceanRun || Desired==OceanRunDiagonal)?1.f:0.f;
 OceanRunMorph=RunBlend?GaitWeight:FMath::FInterpTo(OceanRunMorph,TargetMorph,DeltaSeconds,10.f);
 GetMesh()->SetMorphTarget(TEXT("OceanRunLeftLeg"),OceanRunMorph);
 if (Desired==OceanJump && GetCharacterMovement()->IsFalling() && OceanActionTime<=0.f)
 {
  // Match the pose to the actual ballistic phase rather than clip duration.
  const float LaunchSpeed=FMath::Max(1.f,GetCharacterMovement()->JumpZVelocity);
  const float Phase=FMath::Clamp(.5f-.5f*Velocity.Z/LaunchSpeed,0.f,.88f);
  // Never scrub backward or reach the ground-compression pose while still airborne.
  OceanJumpPhase=FMath::FInterpTo(OceanJumpPhase,FMath::Max(OceanJumpPhase,Phase),DeltaSeconds,18.f);
  SetOceanClipRate(0.f);
  if(BlendAnim) BlendAnim->SetTime(OceanJumpPhase*Desired->GetPlayLength());
  else if(auto* Player=GetMesh()->GetSingleNodeInstance()) Player->SetPosition(OceanJumpPhase*Desired->GetPlayLength(),false);
 }
 if(IsClimbingStern())
 {
  const float Phase=SternClimbPhase()/(2.f*PI);
  const float Time=(Phase-FMath::FloorToFloat(Phase))*Desired->GetPlayLength();
  SetOceanClipRate(0.f);
  if(BlendAnim)BlendAnim->SetTime(Time);
  else if(auto* Player=GetMesh()->GetSingleNodeInstance())Player->SetPosition(Time,false);
 }
 else if (bLoop)
 {
  const bool bRunning=Desired && (Desired==OceanRun || Desired==OceanRunDiagonal);
  float Rate=Desired==OceanSwim?FMath::Clamp(Velocity.Size()/230.f,.72f,1.8f):1.f;
  if(IsGait(Desired))
  {
   // Blender STRIDE distances in cm. Time scales with the actual imported clip
   // length so switching to the longer diagonal cycle keeps the boots planted.
   const float MeshScale=FMath::Abs(static_cast<float>(GetMesh()->GetComponentScale().X));
   const float RunPortion=RunBlend?GaitWeight:(bRunning?1.f:0.f);
   const float CycleCm=FMath::Lerp(114.f,348.f,RunPortion)*MeshScale;
   Rate=FMath::Clamp(Speed*Desired->GetPlayLength()/FMath::Max(1.f,CycleCm),.04f,3.f);
  }
  SetOceanClipRate(Rate);
 }
 if(BlendAnim) BlendAnim->Advance(DeltaSeconds);
 // Each half-cycle starts with the opposite foot making contact.
 if(IsLocallyControlled() && IsGait(Desired) && !bSwimmingPool && Speed>20.f && GetCharacterMovement()->IsMovingOnGround())
 {
  const float FootPhase=OceanClipPosition()/FMath::Max(.01f,Desired->GetPlayLength());
  if((OceanFootPhase<0.f || (OceanFootPhase<.5f)!=(FootPhase<.5f)) && StepAudioTime<=0.f)
  {
   if(FootstepSound && !IsSneakingAboard())
    UGameplayStatics::PlaySoundAtLocation(this,FootstepSound,GetActorLocation(),MasterVolume*FootstepVolume);
   StepAudioTime=.12f;
  }
  OceanFootPhase=FootPhase;
 }
 else OceanFootPhase=-1.f;
}
UAnimSequence* ACryptHero::FindSkillClip(int32 SkillIndex)
{
 const FString Path=FString::Printf(TEXT("/Game/Characters/OceanSerenity/OceanSerenityOcean_Skill%02d.OceanSerenityOcean_Skill%02d"),SkillIndex,SkillIndex);
 auto* Clip=LoadObject<UAnimSequence>(nullptr,*Path);
 if(!Clip || !OceanIdle || Clip->GetSkeleton()!=OceanIdle->GetSkeleton())
 {
  AppendEvent(TEXT("This movement is unavailable on the current rig."));
  return nullptr;
 }
 return Clip;
}

void ACryptHero::PreviewAbility(int32 SkillIndex,int32 Tier)
{
 if(!IsSkillTrial() || !bInventoryOpen || IsPreviewingSkill() || SkillIndex<0 ||
    SkillIndex>=CryptSkills::Count || Tier<0 || Tier>=3 || !GetMesh()) return;
 if(IsRiding() || bSwimmingPool || SailingShip.IsValid() || IsSeated() || StrikeDuration>0.f ||
    !GetCharacterMovement()->IsMovingOnGround())
 {
  AppendEvent(TEXT("Try the movement while standing on solid ground."));
  return;
 }
 auto* Clip=FindSkillClip(SkillIndex);
 if(!Clip)return;
 ShowSkillWeapon(SkillIndex);
 // Frame the hero and the projected impact from the side. The inventory stays
 // open to block combat input, and the controller's saved view never changes.
 CameraBoom->bUsePawnControlRotation=false;
 CameraBoom->SetRelativeRotation(FRotator(-12.,-58.,0.));
 CameraBoom->SocketOffset=FVector(0,60,0);
 SkillPreviewTime=SkillAnimation::Duration;
 PlayOceanAction(Clip,SkillPreviewTime);
 const FVector Target=GetActorLocation()+GetActorForwardVector()*165.+FVector(0,0,105.-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 SpellCastVisual::PlaySkill(this,SkillVisuals,SkillIndex,Tier,Target,true);
}

void ACryptHero::PlayOceanAction(UAnimSequence* Sequence,float Duration)
{
 if (!Sequence || !GetMesh()) return;
 if (Sequence==OceanAttack && !GetCharacterMovement()->IsFalling() && !bSwimmingPool)
 {
  const float Speed=GetVelocity().Size2D();
  if (Speed>195.f && OceanRunAttack) Sequence=OceanRunAttack;
  else if (Speed>15.f && OceanWalkAttack) Sequence=OceanWalkAttack;
 }
 ActiveOceanAnimation=Sequence;
 OceanActionTime=Duration;
 StartOceanClip(Sequence,false,0.f,bSwordThrust?.065f:.12f);
 SetOceanClipRate(Sequence->GetPlayLength()/FMath::Max(Duration,.05f));
}
void ACryptHero::StartOceanClip(UAnimSequence* Sequence,bool bLoop,float Position,float BlendSeconds)
{
 if(!Sequence || !GetMesh()) return;
 if(auto* Anim=Cast<UCryptHeroAnimInstance>(GetMesh()->GetAnimInstance()))
  Anim->SetClip(Sequence,bLoop,Position,BlendSeconds);
 else
 {
  GetMesh()->PlayAnimation(Sequence,bLoop);
  if(auto* Player=GetMesh()->GetSingleNodeInstance())
  {
   Player->SetPlayRate(1.f);
   Player->SetPosition(Position,false);
  }
 }
}
float ACryptHero::OceanClipPosition() const
{
 if(auto* Anim=Cast<UCryptHeroAnimInstance>(GetMesh()->GetAnimInstance())) return Anim->GetTime();
 if(auto* Player=GetMesh()->GetSingleNodeInstance()) return Player->GetCurrentTime();
 return 0.f;
}
void ACryptHero::SetOceanClipRate(float Rate)
{
 if(auto* Anim=Cast<UCryptHeroAnimInstance>(GetMesh()->GetAnimInstance())) Anim->SetRate(Rate);
 else if(auto* Player=GetMesh()->GetSingleNodeInstance()) Player->SetPlayRate(Rate);
}
bool ACryptHero::ArriveAtHost(const FVector& At,float Yaw)
{
 auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 if(!Mode || !Mode->PrepareFrontier(At))return false;
 const FRotator Facing(0,Yaw,0);
 const FVector Side=Facing.RotateVector(FVector(0,125,0));
 for(const FVector& Spot:{At+Side,At-Side,At})
 {
  FHitResult Floor;
  const FCollisionQueryParams Query(SCENE_QUERY_STAT(CoopArrival),false,this);
  if(Spot!=At && (!GetWorld()->LineTraceSingleByChannel(Floor,Spot,Spot-FVector(0,0,160),ECC_Visibility,Query)
      || Floor.ImpactNormal.Z<.7))continue;
  if(!ClearHeroCapsule(this,Spot) || !TeleportTo(Spot,Facing,false,false))continue;
  StableHorse();
  LeaveStern();
  GetCharacterMovement()->StopMovementImmediately();
  GetCharacterMovement()->SetMovementMode(MOVE_Falling);
  TravelView.reset();
  if(Controller)Controller->SetControlRotation(FRotator(-12.,Yaw,0.));
  return true;
 }
 return false;
}

void ACryptHero::SetupPlayerInputComponent(UInputComponent* Input)
{
 Super::SetupPlayerInputComponent(Input);
 BindGamepad(Input);
 Input->BindTouch(IE_Pressed,this,&ACryptHero::TouchPressed);
 Input->BindTouch(IE_Released,this,&ACryptHero::TouchReleased);
 Input->BindTouch(IE_Repeat,this,&ACryptHero::TouchMoved);
 Input->BindAxis("MoveForward",this,&ACryptHero::MoveForward);
 Input->BindAxis("MoveRight",this,&ACryptHero::MoveRight);
 Input->BindAxis("Turn",this,&ACryptHero::Turn);
 Input->BindAxis("LookUp",this,&ACryptHero::LookUp);
 Input->BindAxis("TurnRate",this,&ACryptHero::TurnRate);
 Input->BindAxis("LookUpRate",this,&ACryptHero::LookUpRate);
 Input->BindAction("Jump",IE_Pressed,this,&ACryptHero::JumpOrSwim);
 Input->BindAction("Attack",IE_Pressed,this,&ACryptHero::AttackPressed);
 Input->BindAction("Attack",IE_Released,this,&ACryptHero::AttackReleased);
 Input->BindAction("Spin",IE_Pressed,this,&ACryptHero::SpinAttack);
 Input->BindAction("Interact",IE_Pressed,this,&ACryptHero::Interact);
 Input->BindKey(EKeys::Up,IE_Pressed,this,&ACryptHero::PreviousJob);
 Input->BindKey(EKeys::Down,IE_Pressed,this,&ACryptHero::NextJob);
 Input->BindKey(EKeys::Escape,IE_Pressed,this,&ACryptHero::CloseGuild);
 Input->BindKey(EKeys::Enter,IE_Pressed,this,&ACryptHero::ConfirmRoom);
 Input->BindKey(EKeys::Escape,IE_Pressed,this,&ACryptHero::LeaveDesk);
 Input->BindKey(EKeys::Android_Back,IE_Pressed,this,&ACryptHero::PhoneBack);
 Input->BindKey(EKeys::Left,IE_Pressed,this,&ACryptHero::PreviousRoom);
 Input->BindKey(EKeys::Right,IE_Pressed,this,&ACryptHero::NextRoom);
 Input->BindKey(EKeys::B,IE_Pressed,this,&ACryptHero::BookShortcut);
 Input->BindKey(EKeys::Tab,IE_Pressed,this,&ACryptHero::ToggleInventory);
 Input->BindKey(EKeys::One,IE_Pressed,this,&ACryptHero::CastFire);
 Input->BindKey(EKeys::Two,IE_Pressed,this,&ACryptHero::CastStorm);
 Input->BindKey(EKeys::R,IE_Pressed,this,&ACryptHero::CycleWeapon);
 Input->BindKey(EKeys::Z,IE_Pressed,this,&ACryptHero::FirePort);
 Input->BindKey(EKeys::X,IE_Pressed,this,&ACryptHero::FireStarboard);
 Input->BindKey(EKeys::F5,IE_Pressed,this,&ACryptHero::SaveProgress);
 Input->BindKey(EKeys::F9,IE_Pressed,this,&ACryptHero::RestoreProgress);
}
void ACryptHero::UpdateSwimming(float DeltaSeconds)
{
 auto* Movement=GetCharacterMovement();
 const FVector Position=GetActorLocation();
 const double Radius=CryptWorld::PoolRadius(Position.X,Position.Y);
 const double SeaFloor=CryptDungeons::GetGroundHeight(Position.X,Position.Y);
 const double CapsuleHalfHeight=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const double FeetZ=Position.Z-CapsuleHalfHeight;
 const bool bAtSea=SeaFloor<CryptWorld::SeaLevel-55.f &&
  FeetZ<CryptWorld::SeaLevel+(bSwimmingPool?55.:35.) &&
  Position.Z>=SeaFloor-220. && GetChartIndex()==INDEX_NONE;
 const Frontier::Point At{Position.X,Position.Y};
 const double SurfaceRiver=Frontier::SwimLevel(At);
 const bool bAtRiver=SurfaceRiver>Frontier::Sea &&
  SeaFloor<SurfaceRiver-55. && FeetZ<SurfaceRiver+(bSwimmingPool?55.:35.) &&
  Position.Z>SeaFloor-220. && GetChartIndex()==INDEX_NONE;
 const bool bAtPool=Radius<(bSwimmingPool?1.02:.99) && SeaFloor<CryptWorld::PoolSurface-35.f &&
  FeetZ<CryptWorld::PoolSurface+(bSwimmingPool?55.f:35.f) && Position.Z>SeaFloor-100.f;
 const double CR=CryptWorld::CastleRadius(Position.X,Position.Y);
 const bool bAtMoat=CR>CryptWorld::MoatInner && CR<CryptWorld::MoatOuter &&
  SeaFloor<CryptWorld::MoatSurface-50 && FeetZ<CryptWorld::MoatSurface+35 && Position.Z>SeaFloor-100;
 const bool bInCanal=CryptWorld::RavenCanalWater(Position.X,Position.Y);
 const double RavenDepth=CryptWorld::RavenWaterZ-SeaFloor;
 const bool bAtRavenWater=(bInCanal?RavenBanks::Swim(RavenDepth,bSwimmingPool):
  (RavenDepth>50. && CryptWorld::RavenHarborWater(Position.X,Position.Y))) &&
  FeetZ<CryptWorld::RavenWaterZ+35 && Position.Z>SeaFloor-100;
 const bool bInside=!SailingShip.IsValid() && (bAtSea || bAtPool || bAtMoat || bAtRavenWater || bAtRiver);
 if(!bInside)
 {
  if(bSwimmingPool && Movement->MovementMode==MOVE_Flying)
  {
   // Keep steering into shore without launching out of a fast swim.
   if(bInCanal || SurfaceRiver>Frontier::Sea)
   {
    Movement->Velocity.Z=0.;
    Movement->Velocity=Movement->Velocity.GetClampedToMaxSize2D(Movement->MaxWalkSpeed);
   }
   Movement->SetMovementMode(MOVE_Falling);
  }
  bSwimmingPool=false;
  SwimDepthInput=0.f;
  SwimBurstTime=0.f;
  SwimBurstCooldown=0.f;
  return;
 }
 if(!bSwimmingPool || Movement->MovementMode!=MOVE_Flying)
 {
  bSwimmingPool=true;
  SwimTargetZ=Position.Z;
  StopJumping();
  OceanActionTime=0.f;
  Movement->MaxFlySpeed=290.f;
  Movement->SetMovementMode(MOVE_Flying);
 }
 SwimBurstCooldown=FMath::Max(0.f,SwimBurstCooldown-DeltaSeconds);
 SwimBurstTime=FMath::Max(0.f,SwimBurstTime-DeltaSeconds);
 if(SwimBurstTime>0.f)
 {
  Movement->MaxFlySpeed=850.f;
  // Ease into the burst instead of snapping horizontal velocity; depth remains independently controlled.
  const FVector HorizontalVelocity(Movement->Velocity.X,Movement->Velocity.Y,0.);
  const FVector BurstVelocity=FMath::VInterpTo(HorizontalVelocity,SwimBurstDirection*850.f,DeltaSeconds,5.f);
  Movement->Velocity.X=BurstVelocity.X;
  Movement->Velocity.Y=BurstVelocity.Y;
 }
 else Movement->MaxFlySpeed=290.f;
 // Keep the capsule in swimming movement even when it contacts the bed.
 const double SurfaceZ=bAtRiver?SurfaceRiver:bAtRavenWater?CryptWorld::RavenWaterZ:bAtMoat?CryptWorld::MoatSurface:bAtSea?CryptWorld::SeaLevel:CryptWorld::PoolSurface;
 const double SurfaceLimit=SurfaceZ+38.;
 const double Floor=bAtSea?SeaFloor:CryptDungeons::GetGroundHeight(Position.X,Position.Y);
 const double BottomLimit=FMath::Min(SurfaceLimit,Floor+CapsuleHalfHeight+12.);
 SwimTargetZ=FMath::Clamp(SwimTargetZ+SwimDepthInput*215.*DeltaSeconds,BottomLimit,SurfaceLimit);
 const double VerticalSpeed=(SwimTargetZ-Position.Z)*8.;
 Movement->Velocity.Z=FMath::Clamp(VerticalSpeed,-235.,290.);
 // MoveForward already supplies horizontal input; avoid doubling it at the surface.
}

void ACryptHero::JumpOrSwim()
{
 if(MenuOpen() || bLeaving)return;
 if(IsRiding() || IsSeated() || MeleeMovement::isMove(SkillStrike.action.skill))return;
 if(IsClimbingStern()){LeaveStern();return;}
 if(SailingShip.IsValid()) return;
 if(!bSwimmingPool)
 {
  Jump();
  return;
 }
 if(SwimBurstCooldown>0.f) return;
 SwimBurstDirection=GetVelocity().GetSafeNormal2D();
 if(SwimBurstDirection.IsNearlyZero())
  SwimBurstDirection=GetActorForwardVector().GetSafeNormal2D();
 SwimBurstTime=1.5f;
 SwimBurstCooldown=1.65f;
}

void ACryptHero::MoveForward(float V)
{
 if(MenuOpen() || bLeaving)return;
 if(GamepadMenuOpen()){MoveAxes.Y=SwimDepthInput=SailThrottle=0.f;return;}
 MoveAxes.Y=FMath::Clamp(V,-1.f,1.f);
 if(IsSeated() || bInventoryOpen || ((bSpinStrike || SkillStrike.active()) && StrikeDuration>0.f)) return;
 if(bSwimmingPool)
 {
  SwimDepthInput=FMath::Abs(V)>.12f?FMath::Clamp(V,-1.f,1.f):0.f;
  // Descending should not also propel the swimmer forward.
  if(V>.12f) AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::X),V);
  return;
 }
 if(SailingShip.IsValid())
 {
  SailThrottle=bGuestSession?0.f:V;
  return;
 }
 // Walking uses the combined radial input once per frame.
}

void ACryptHero::MoveRight(float V)
{
 if(MenuOpen() || bLeaving)return;
 if(GamepadMenuOpen()){MoveAxes.X=HelmInput=0.f;return;}
 MoveAxes.X=FMath::Clamp(V,-1.f,1.f);
 if(IsSeated() || bInventoryOpen || ((bSpinStrike || SkillStrike.active()) && StrikeDuration>0.f)) return;
 if(SailingShip.IsValid())
 {
  HelmInput=bGuestSession?0.f:V;
  return;
 }
 if(bSwimmingPool && FMath::Abs(V)>.01f) AddMovementInput(FRotationMatrix(FRotator(0,GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::Y),V);
}

void ACryptHero::ApplyPrecisionMovement(float DeltaSeconds)
{
 if(IsClimbingStern() || bInventoryOpen || IsSeated() || bSwimmingPool || SailingShip.IsValid() || IsPreviewingSkill())
 {
  TravelView.reset();
  return;
 }
 const bool bLocked=(bSpinStrike || SkillStrike.active()) && StrikeDuration>0.f;
 FRotator View=GetControlRotation();
 double MoveYaw=View.Yaw;
 if(Controller && IsLocallyControlled() && !bBowAiming)
 {
  // Track releases even during a skill. Never orbit the camera with a spin.
  const double NewYaw=TravelView.update(View.Yaw,MoveAxes.X,MoveAxes.Y,DeltaSeconds,!bLocked);
  if(NewYaw!=View.Yaw)
  {
   View.Yaw=NewYaw;
   Controller->SetControlRotation(View);
  }
  MoveYaw=TravelView.basis(NewYaw);
 }
 else TravelView.reset();
 if(bLocked)return;
 FVector2D Input=CryptPrecision::RadialStick(MoveAxes);
 if(Input.IsNearlyZero()) return;
 // Lower stick travel gives fine walking control; the outer travel rolls into a run.
 const double Strength=Input.Size();
 const double WalkPart=FMath::Min(Strength/.60,1.)*.34;
 const double RunPart=FMath::Max(0.,(Strength-.60)/.40);
 const double RunEase=RunPart*RunPart*(3.-2.*RunPart);
 Input*=((WalkPart+.66*RunEase)/Strength);
 if(IsSneakingAboard() && Input.SizeSquared()>.27*.27)Input=Input.GetSafeNormal()*.27;
 const FRotationMatrix Facing(FRotator(0,MoveYaw,0));
 AddMovementInput(Facing.GetUnitAxis(EAxis::X),Input.Y);
 AddMovementInput(Facing.GetUnitAxis(EAxis::Y),Input.X);
}
void ACryptHero::Turn(float V)
{
 if(MenuOpen() || bLeaving)return;
 if(bInventoryOpen || IsSeated() || FMath::IsNearlyZero(V))return;
 TravelView.manualLook();
 AddControllerYawInput(V*Realm.LookScale());
}
void ACryptHero::LookUp(float V)
{
 if(MenuOpen() || bLeaving)return;
 if(bInventoryOpen || IsSeated() || FMath::IsNearlyZero(V))return;
 TravelView.manualLook();
 AddControllerPitchInput(V*Realm.LookScale()*(Realm.Control[RealmUI::Flip]?-1.f:1.f));
}
void ACryptHero::TurnRate(float V)
{
 if(MenuOpen() || bLeaving)return;
 const float Axis=CryptPrecision::CameraAxis(V);
 if(!Controller || GamepadMenuOpen() || IsSeated() || FMath::IsNearlyZero(Axis)) return;
 TravelView.manualLook();
 FRotator Aim=GetControlRotation();
 Aim.Yaw=FRotator::NormalizeAxis(Aim.Yaw+Axis*(bBowAiming?92.f:150.f)*Realm.LookScale()*GetWorld()->GetDeltaSeconds());
 Controller->SetControlRotation(Aim);
}
void ACryptHero::LookUpRate(float V)
{
 if(MenuOpen() || bLeaving)return;
 const float Axis=CryptPrecision::CameraAxis(V);
 if(!Controller || GamepadMenuOpen() || IsSeated() || FMath::IsNearlyZero(Axis)) return;
 TravelView.manualLook();
 FRotator Aim=GetControlRotation();
 Aim.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch)+Axis*(Realm.Control[RealmUI::Flip]?-1.f:1.f)*(bBowAiming?68.f:105.f)*Realm.LookScale()*GetWorld()->GetDeltaSeconds(),-65.,65.);
 Controller->SetControlRotation(Aim);
}

bool ACryptHero::PressMap(int32 Finger,FVector2D Point,const FCryptHudLayout& Layout)
{
 if(IsSeated() || bInventoryOpen || bSpellBookOpen || bReagentShop || bBowAiming || IsPreviewingSkill()) return false;
 const auto P=GetActorLocation();
 const TravelMap::Layout Area(Layout,P.X,P.Y,ChartIndex!=INDEX_NONE,HasCastleChart() || RavenTravel::KeepChart(P.X,P.Y,P.Z));
 return MapGesture.press(Finger,Area.target(Point),Area.onSheet(MapGesture.page,Point),FPlatformTime::Seconds());
}

void ACryptHero::AttackPressed()
{
 if(IsClimbingStern())return;
 if(auto* PC=Cast<APlayerController>(GetController()))
 {
  float X=0.f,Y=0.f;
  int32 W=0,H=0;
  PC->GetViewportSize(W,H);
  if(Realm.IsOpen())
  {
   if(W>0 && H>0 && PC->GetMousePosition(X,Y))HandleRealm(Realm.Press(TravelMap::Mouse,X,Y,W,H,FPlatformTime::Seconds()));
   return;
  }
  if(CoopMenu.IsOpen())
  {
   if(W>0 && H>0 && PC->GetMousePosition(X,Y))CoopPress(FVector2D(X,Y),W,H);
   return;
  }
  if(bRavenLiftOpen)
  {
   if(W>0 && H>0 && PC->GetMousePosition(X,Y))
    ChooseLiftStop(RavenTravel::Panel(W,H).choice(X,Y));
   return;
  }
  if(W>0 && H>0 && PC->GetMousePosition(X,Y) &&
     PressMap(TravelMap::Mouse,FVector2D(X,Y),FCryptHudLayout(W,H))) return;
 }
 if(EquippedWeapon==ECryptWeapon::Bow) BeginBowAim(INDEX_NONE);
 else if(EquippedWeapon==ECryptWeapon::Sword) BeginSwordInput(INDEX_NONE);
 else Attack();
}

void ACryptHero::AttackReleased()
{
 if(Realm.IsOpen())HandleRealm(Realm.Release(TravelMap::Mouse));
 if(MenuOpen() || bLeaving)return;
 if(MapGesture.release(TravelMap::Mouse,FPlatformTime::Seconds())) return;
 if(bBowAiming && BowAimFinger==INDEX_NONE) EndBowAim(true);
 EndSwordInput(INDEX_NONE);
}

namespace { constexpr double SwordHoldSeconds=.32; }
void ACryptHero::BeginSwordInput(int32 Finger)
{
 if(IsRiding() || SkillStrike.active() || bSwordInputHeld || bInventoryOpen || IsSeated() || bSwimmingPool || Health<=0.f || EquippedWeapon!=ECryptWeapon::Sword) return;
 bSwordInputHeld=true; bSwordHoldFired=false; SwordInputFinger=Finger;
 SwordInputStart=GetWorld()->GetRealTimeSeconds();
}
void ACryptHero::CancelSwordInput()
{
 bSwordInputHeld=false; bSwordHoldFired=false; SwordInputFinger=INDEX_NONE;
}
void ACryptHero::UpdateSwordInput()
{
 if(!bSwordInputHeld) return;
 if(IsRiding() || bInventoryOpen || IsSeated() || bSwimmingPool || Health<=0.f || EquippedWeapon!=ECryptWeapon::Sword) { CancelSwordInput(); return; }
 if(!bSwordHoldFired && GetWorld()->GetRealTimeSeconds()-SwordInputStart>=SwordHoldSeconds)
 {
  bSwordHoldFired=true;
  RequestSwordStrike(true);
 }
}
void ACryptHero::EndSwordInput(int32 Finger)
{
 if(!bSwordInputHeld || SwordInputFinger!=Finger) return;
 const bool bHeld=GetWorld()->GetRealTimeSeconds()-SwordInputStart>=SwordHoldSeconds;
 const bool bFire=!bSwordHoldFired && !bInventoryOpen && !IsSeated() && !bSwimmingPool && Health>0.f && EquippedWeapon==ECryptWeapon::Sword;
 CancelSwordInput();
 if(bFire) RequestSwordStrike(bHeld);
}

FVector ACryptHero::GetBowAimOrigin() const
{
 return GetActorLocation()+FVector(0,0,52);
}

void ACryptHero::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
 Super::CalcCamera(DeltaTime,OutResult);
 if(const AActor* PilotVessel=SailingShip.Get();PilotVessel && !bBowAiming)
 {
  // Orbit the entire ship. A little lead along the view axis keeps the
  // sea ahead visible both over the bow and when looking down a gun line.
  FRotator NavalView=GetControlRotation().GetNormalized();
  NavalView.Pitch=FMath::Clamp(NavalView.Pitch,-65.,-10.);
  NavalView.Roll=0.;
  const double HullScale=PilotVessel->GetActorScale3D().X;
  const FVector NavalLead=FRotator(0.,NavalView.Yaw,0.).Vector()*(220.*HullScale);
  const FVector NavalPivot=PilotVessel->GetActorLocation()+NavalLead+FVector(0.,0.,665.*HullScale);
  const double NavalRadius=3250.*HullScale;
  FCollisionQueryParams NavalQuery(SCENE_QUERY_STAT(SailingCamera),false,this);
  NavalQuery.AddIgnoredActor(PilotVessel);
  // A normal spring arm can retract inside a sail or the aftercastle.
  // Instead, lift the eye along the same orbit as a cliff approaches.
  // Only a roof directly overhead can force the final arm to shorten.
  for(int32 ProbeIndex=0;ProbeIndex<3;++ProbeIndex)
  {
   const FVector ToNavalEye=-NavalView.Vector();
   OutResult.Location=NavalPivot+ToNavalEye*NavalRadius;
   FHitResult ShoreHit;
   if(!GetWorld()->SweepSingleByChannel(ShoreHit,NavalPivot,OutResult.Location,
      FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(48.f),NavalQuery)) break;
   const double ClearPart=FMath::Max(0.,double(ShoreHit.Time)-.018);
   if(ProbeIndex==2)
   {
    OutResult.Location=NavalPivot+ToNavalEye*(NavalRadius*ClearPart);
    break;
   }
   NavalView.Pitch=ProbeIndex==0
    ?-FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(ToNavalEye.Size2D()*ClearPart,0.,1.)))
    :-89.9;
  }
  OutResult.Rotation=NavalView;
  // Preserve the vertical field of view across wide Android screens.
  if(const auto* PilotController=Cast<APlayerController>(GetController()))
  {
   int32 NavalWidth=0,NavalHeight=0;
   PilotController->GetViewportSize(NavalWidth,NavalHeight);
   if(NavalWidth>0 && NavalHeight>0)
   {
    OutResult.AspectRatio=float(NavalWidth)/float(NavalHeight);
    OutResult.bConstrainAspectRatio=true;
   }
  }
  const float NavalAspect=FMath::Clamp(OutResult.AspectRatio,1.48f,2.45f);
  OutResult.FOV=FMath::RadiansToDegrees(2.f*FMath::Atan(.59f*NavalAspect));
  return;
 }
 if(Inn.desk() || Inn.inBed()){InnCamera(OutResult);return;}
 if(bWatchingStage)
 {
  // Keep the camera above the front lip and directly behind the row.
  // An offset based on chair yaw would swing the last seat toward the fire.
  const double Floor=GetActorLocation().Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-5.;
  const FVector Focus(CryptWorld::GildedCrownX+CrownService::StageCenter,
   CryptWorld::GildedCrownY+765.,Floor+CrownService::AudienceAim);
  OutResult.Location=GetActorLocation()+FVector(90.,0.,0.);
  // Ease the outer viewpoints a few centimetres inward to clear the velvet wings.
  const double RowCenter=CryptWorld::GildedCrownY+765.;
  OutResult.Location.Y=RowCenter+(OutResult.Location.Y-RowCenter)*(55./61.);
  OutResult.Location.Z=Floor+194.;
  OutResult.Rotation=(Focus-OutResult.Location).Rotation();
  OutResult.FOV=float(CrownService::audienceFov(16./9.));
  if(const auto* PC=Cast<APlayerController>(GetController()))
  {
   int32 Width=0,Height=0;
   PC->GetViewportSize(Width,Height);
   if(Width>0 && Height>0)
   {
    OutResult.AspectRatio=float(Width)/float(Height);
    OutResult.bConstrainAspectRatio=true;
    OutResult.FOV=float(CrownService::audienceFov(OutResult.AspectRatio));
   }
  }
  return;
 }
 if(bPokerOpen)
 {
  // Center the camera on seat zero, perpendicular to the table's long X axis.
  // No yaw offset: the felt and community cards must run horizontally on screen.
  const double Distance=bDiceGame?174.:(bPokerFurnished?310.:350.);
  const double Elevation=bDiceGame?132.:(bPokerFurnished?155.:185.);
  const FVector Target=PokerTableSurface+FVector(0,0,35);
  OutResult.Location=PokerTableSurface+FVector(0,-Distance,Elevation);
  OutResult.Rotation=(Target-OutResult.Location).Rotation();
  OutResult.FOV=58.f;
  if(const auto* PC=Cast<APlayerController>(GetController()))
  {
   int32 Width=0,Height=0;
   PC->GetViewportSize(Width,Height);
   if(Width>0 && Height>0)
   {
    // Keep the same vertical table framing on extra-wide phones.
    OutResult.AspectRatio=float(Width)/float(Height);
    OutResult.bConstrainAspectRatio=true;
    const float Scale=FMath::Max(1.f,OutResult.AspectRatio/1.55f);
    OutResult.FOV=FMath::RadiansToDegrees(2.f*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(29.f))*Scale));
   }
  }
  return;
 }
 if(!bBowAiming)
 {
  if(FVector::DistSquared(OutResult.Location,GetActorLocation())<FMath::Square(55.))
  {
   OutResult.Location=GetActorLocation()+FVector(0,0,60);
   OutResult.Rotation=GetControlRotation();
   OutResult.Rotation.Pitch=FMath::ClampAngle(OutResult.Rotation.Pitch,-55.,55.);
  }
  return;
 }
 OutResult.Location=GetBowAimOrigin();
 OutResult.Rotation=GetControlRotation();
 OutResult.FOV*=.78f;
}

void ACryptHero::BeginBowAim(int32 Finger)
{
 if(IsRiding() || IsClimbingStern() || IsSeated() || bBowAiming || bInventoryOpen || AttackCooldown>0.f || !Controller) return;
 if(Arrows[ArrowType]<=0)
 {
  AppendEvent(TEXT("No arrows of this type."));
  return;
 }
 if(Stamina<8.f*(1.f-Bonus(CryptSkills::Id::Breath))) return;
 TravelView.reset();
 PreAimRotation=GetControlRotation();
 bAimWasHidden=IsHidden();
 bBowAiming=true;
 BowAimFinger=Finger;
 SetActorHiddenInGame(true);
}

void ACryptHero::EndBowAim(bool bShoot)
{
 if(!bBowAiming) return;
 const FVector ShotStart=GetBowAimOrigin();
 const FVector ShotDirection=GetControlRotation().Vector();
 bBowAiming=false;
 BowAimFinger=INDEX_NONE;
 SetActorHiddenInGame(bAimWasHidden);
 if(Controller) Controller->SetControlRotation(PreAimRotation);
 if(bShoot && EquippedWeapon==ECryptWeapon::Bow && !bInventoryOpen)
  FireBow(true,ShotStart,ShotDirection);
}

void ACryptHero::Attack()
{
 if(IsSeated() || bInventoryOpen) return;
 if(EquippedWeapon==ECryptWeapon::Sword) { RequestSwordStrike(false); return; }
 StartStrike(false);
}

void ACryptHero::RequestSwordStrike(bool bFullSwing)
{
 if(IsRiding() || SkillStrike.active() || IsSeated() || bInventoryOpen || bSwimmingPool || Health<=0.f || EquippedWeapon!=ECryptWeapon::Sword) return;
 if(StrikeDuration>0.f && StrikeWeapon==ECryptWeapon::Sword && !bSpinStrike)
 {
  if(SwordComboStep+QueuedSwordModes.Num()<3) QueuedSwordModes.Add(bFullSwing);
  return;
 }
 StartStrike(false,false,bFullSwing);
}

void ACryptHero::SpinAttack()
{
 if(MenuOpen() || bLeaving)return;
 if(IsSeated())return;
 StartStrike(true);
}

void ACryptHero::StartStrike(bool bSpin,bool bContinueSwordCombo,bool bFullSwing)
{
 if(IsRiding() || IsClimbingStern() || SkillStrike.active() || AttackCooldown>0.f || bInventoryOpen || (!bSpin && bBowAiming)) return;
 if(bSpin && (bSwimmingPool || SailingShip.IsValid())) return;
 if(EquippedWeapon==ECryptWeapon::Bow && !bSpin)
 {
  FireBow();
  return;
 }
 const float Cost=bSpin?25.f*(1.f-Bonus(CryptSkills::Id::Balance)):
  (EquippedWeapon==ECryptWeapon::Axe?16.f:10.f)*(1.f-Bonus(CryptSkills::Id::Technique));
 if(Stamina<Cost) { if(bContinueSwordCombo) { QueuedSwordModes.Reset(); SwordComboStep=0; } return; }
 if(!bSpin && EquippedWeapon==ECryptWeapon::Sword)
 {
  SwordComboStep=bContinueSwordCombo?FMath::Min(3,SwordComboStep+1):1;
  if(!bContinueSwordCombo) QueuedSwordModes.Reset();
 }
 else { SwordComboStep=0; QueuedSwordModes.Reset(); }
 StopSneaking();
 VeilTime=0.f;
 Stamina-=Cost;
 if(bSpin)
 {
  EndBowAim(false);
  ConsumeMovementInputVector();
  GetCharacterMovement()->StopMovementImmediately();
 }
 bSpinStrike=bSpin;
 bStrikeResolved=false;
 StrikeWeapon=EquippedWeapon;
 bSwordThrust=!bSpin && StrikeWeapon==ECryptWeapon::Sword && !bFullSwing;
 StrikeAge=0.f;
 TrailSampleTime=0.f;
 StrikeTrail.Reset();
 StrikeDuration=bSpin?1.12f:(StrikeWeapon==ECryptWeapon::Sword?(bSwordThrust?.72f:SwordComboStep==3?.78f:SwordComboStep==2?.62f:.64f):(StrikeWeapon==ECryptWeapon::Axe?.90f:.78f));
 AttackCooldown=StrikeDuration+FMath::Max(.04f,.28f-GetDexterity()*.010f);
 UAnimSequence* AttackClip=OceanAttack;
 if(StrikeWeapon==ECryptWeapon::Sword && OceanSwordAttack)
 {
  AttackClip=SwordComboStep==3?OceanSwordAttack3:SwordComboStep==2?OceanSwordAttack2:OceanSwordAttack;
  if(!AttackClip) AttackClip=OceanSwordAttack;
  if(bSwordThrust && OceanSwordThrust) AttackClip=OceanSwordThrust;
  const float Speed=GetVelocity().Size2D();
  if(!GetCharacterMovement()->IsFalling() && !bSwimmingPool)
  {
   UAnimSequence* Moving=Speed>195.f?(SwordComboStep==3?OceanRunSwordAttack3:SwordComboStep==2?OceanRunSwordAttack2:OceanRunSwordAttack):
    Speed>15.f?(SwordComboStep==3?OceanWalkSwordAttack3:SwordComboStep==2?OceanWalkSwordAttack2:OceanWalkSwordAttack):nullptr;
   if(bSwordThrust) Moving=Speed>195.f?OceanRunSwordThrust:Speed>15.f?OceanWalkSwordThrust:nullptr;
   if(Moving) AttackClip=Moving;
  }
 }
 PlayOceanAction(bSpin?OceanSpin:AttackClip,StrikeDuration);
 if(USoundBase* StrikeSound=StrikeWeapon==ECryptWeapon::Sword || StrikeWeapon==ECryptWeapon::Axe ? SwordSound : PunchSound)
  UGameplayStatics::PlaySoundAtLocation(this,StrikeSound,GetActorLocation(),MasterVolume*EffectsVolume);
}

// Only direct combat events dispatch skills. Bonus hits use the normal enemy
// damage and loot pipeline, without starting another on-hit cascade.
void ACryptHero::TriggerSkill(CryptSkills::Id Skill,ACryptMonster* Enemy,float DamageDealt,ACryptMonster* Exclude)
{
 int32 Tiers=0;
 CryptSkills::Trigger(GetTraining(),Skill,[&](const CryptSkills::Ability& Ability)
 {
  ++Tiers;
  ApplyAbility(Ability,Enemy,DamageDealt,Exclude);
 });
 if(Tiers && !IsPreviewingSkill())
 {
  // All bonuses apply. Rotate through unlocked visuals on repeated hits so
  // several passives can fire together without obscuring the enemy.
  const int32 Index=static_cast<int32>(Skill);
  const int32 Tier=Tiers-1-(SkillVisualCycle[Index]++%Tiers);
  const FVector Point=Enemy?Enemy->GetActorLocation()+FVector(0,0,22):
    GetActorLocation()+GetActorForwardVector()*100.+FVector(0,0,15);
  SpellCastVisual::PlaySkill(this,SkillVisuals,Index,Tier,Point,false);
 }
}

void ACryptHero::ApplyAbility(const CryptSkills::Ability& Ability,ACryptMonster* Enemy,float DamageDealt,ACryptMonster* Exclude)
{
 using Kind=CryptSkills::Effect;
 const float N=Ability.Amount;
 switch(Ability.Kind)
 {
  case Kind::Stamina: Stamina=FMath::Min(100.f,Stamina+N); return;
  case Kind::Mana: Mana=FMath::Min(75.f,Mana+N); return;
  case Kind::Heal: Health=FMath::Min(100.f,Health+N); return;
  case Kind::Drain: Health=FMath::Min(100.f,Health+DamageDealt*N*.01f); return;
  case Kind::Quick: AttackCooldown=FMath::Max(0.f,AttackCooldown-N); return;
  case Kind::Recharge: SpellCooldown=FMath::Max(0.f,SpellCooldown-N); return;
  case Kind::Guard: HurtCooldown=FMath::Max(HurtCooldown,N); return;
  case Kind::Arrow: Arrows[0]=FMath::Min(999,Arrows[0]+int32(N)); return;
  case Kind::Mend: RecoveryDelay=FMath::Min(RecoveryDelay,N); return;
  case Kind::Block: return; // Reduced before damage is deducted.
  default: break;
 }
 if(!Enemy) return;
 const bool Alive=Enemy->GetRemainingHealth()>0.f;
 switch(Ability.Kind)
 {
  case Kind::Burn: if(Alive) Enemy->ApplyArrowEffect(true,int32(N)); return;
  case Kind::Poison: if(Alive) Enemy->ApplyArrowEffect(false,int32(N)); return;
  case Kind::Expose: if(Alive) Enemy->ExposeArmor(N); return;
  case Kind::Root: if(Alive) Enemy->Pin(N); return;
  case Kind::Stagger: if(Alive) Enemy->Stagger(N); return;
  default: break;
 }
 const bool Heat=Ability.Kind==Kind::Flame || Ability.Kind==Kind::Blast;
 const ECryptDamage Element=Heat?ECryptDamage::Fire:ECryptDamage::Storm;
 const FVector Origin=Enemy->GetActorLocation();
 const auto Strike=[&](ACryptMonster* Other,FVector From)
 {
  ShowSpell(From,Other->GetActorLocation(),Element,Heat?FLinearColor(1.f,.29f,.04f):FLinearColor(.35f,.72f,1.f));
  Other->TakeHit(N,GetDexterity(),Element);
 };
 if(Ability.Kind==Kind::Flame || Ability.Kind==Kind::Bolt)
 {
  if(Alive) Strike(Enemy,GetActorLocation());
  return;
 }
 const bool Single=Ability.Kind==Kind::Bounce;
 double Best=FMath::Square(Single?550.:340.);
 ACryptMonster* Next=nullptr;
 if(Ability.Kind==Kind::Blast) SpawnFlame(Origin,Origin+FVector(0,0,90),75.,.42f,true,0.f);
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  if(*It==Enemy || *It==Exclude || It->GetRemainingHealth()<=0.f) continue;
  const double D=FVector::DistSquared(Origin,It->GetActorLocation());
  if(D>Best || !CombatVisible(Enemy,*It)) continue;
  if(Single) { Best=D; Next=*It; }
  else Strike(*It,Origin);
 }
 if(Next) Strike(Next,Origin);
}

bool ACryptHero::InSkillRange(ACryptMonster* Foe,CryptSkills::Id Id) const
{
 return IsValid(Foe) && Foe->GetRemainingHealth()>0.f &&
   FVector::DistSquared(GetActorLocation(),Foe->GetActorLocation())<=FMath::Square(SwordSlot::range(Id,GetTraining())) &&
   CombatVisible(this,Foe);
}

void ACryptHero::ResolveStrike()
{
 const float Reach=bSpinStrike?(WeaponReach()+40.f)*(1.f+Bonus(CryptSkills::Id::Sweep)):WeaponReach();
 bool bEnemyInArc=false;
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  if(It->GetRemainingHealth()<=0.f) continue;
  const FVector Offset=It->GetActorLocation()-GetActorLocation();
  if(!bSpinStrike && StrikeWeapon==ECryptWeapon::Unarmed && !GripBone.IsNone())
  {
   // Match the contact point used by the animated fist trail, not a wide attack cone.
   const FVector Wrist=GetMesh()->GetSocketLocation(GripBone);
   FVector Fist=Wrist;
   if(GetMesh()->DoesSocketExist(TEXT("forearm_R")))
    Fist+=(Wrist-GetMesh()->GetSocketLocation(TEXT("forearm_R"))).GetSafeNormal()*12.f;
   const FVector Previous=StrikeTrail.IsEmpty()?Fist:StrikeTrail.Last();
   FVector Center,Extent;
   It->GetActorBounds(false,Center,Extent);
   const FBox Target(Center-Extent-FVector(12.f),Center+Extent+FVector(12.f));
   if(!FMath::LineBoxIntersection(Target,Previous,Fist,Fist-Previous) && !Target.IsInsideOrOn(Fist)) continue;
  }
  else
  {
   if(Offset.SizeSquared()>=FMath::Square(Reach)) continue;
   if(!bSpinStrike && FVector::DotProduct(GetActorForwardVector(),Offset.GetSafeNormal())<=(bSwordThrust?.88f:.25f)) continue;
  }
  if(CombatVisible(this,*It))
  {
   bEnemyInArc=true;
   using Skill=CryptSkills::Id;
   float Power=WeaponDamage();
   if(bSpinStrike) Power*=1.20f*(1.f+Bonus(Skill::Whirlwind));
   if(bSwordThrust) Power*=1.f+Bonus(Skill::Thrust);
   if(SwordComboStep>1) Power*=1.f+(SwordComboStep-1)*Bonus(Skill::Combo);
   const float Before=It->GetRemainingHealth();
   const bool Wounded=Before<It->Stats().Health*.30f;
   const bool CriticalHit=Bonus(Skill::Critical)>0.f && FMath::FRand()<Bonus(Skill::Critical);
   if(Wounded) Power*=1.f+Bonus(Skill::Execute);
   if(CriticalHit) Power*=1.5f;
   if(It->TakeHit(Power,GetDexterity(),ECryptDamage::Physical))
   {
    const float Dealt=Before-It->GetRemainingHealth();
    if(StrikeWeapon==ECryptWeapon::Sword) TriggerSkill(Skill::Sword,*It,Dealt);
    if(StrikeWeapon==ECryptWeapon::Axe) TriggerSkill(Skill::Axe,*It,Dealt);
    if(StrikeWeapon==ECryptWeapon::Spear) TriggerSkill(Skill::Spear,*It,Dealt);
    if(StrikeWeapon==ECryptWeapon::Unarmed) TriggerSkill(Skill::Fists,*It,Dealt);
    if(bSwordThrust) TriggerSkill(Skill::Thrust,*It,Dealt);
    if(SwordComboStep>1) TriggerSkill(Skill::Combo,*It,Dealt);
    if(CriticalHit) TriggerSkill(Skill::Critical,*It,Dealt);
    if(Wounded) TriggerSkill(Skill::Execute,*It,Dealt);
    if(bSpinStrike)
    {
     TriggerSkill(Skill::Whirlwind,*It,Dealt);
     TriggerSkill(Skill::Balance,*It,Dealt);
     if(Offset.SizeSquared()>240.*240.) TriggerSkill(Skill::Sweep,*It,Dealt);
    }
    else TriggerSkill(Skill::Technique,*It,Dealt);
   }
   // A punch may sample several frames, but damage is resolved only once.
   if(!bSpinStrike && (StrikeWeapon==ECryptWeapon::Unarmed || bSwordThrust))
   {
    bStrikeResolved=true;
    return;
   }
  }
 }
 // Preserve enemy priority, including dodges. A tracked punch can sample
 // several frames, so latch the first resident contact like a monster hit.
 if(bEnemyInArc || bGuestSession || bLeaving || Health<=0.f)return;
 using Skill=CryptSkills::Id;
 float ResidentPower=WeaponDamageFor(StrikeWeapon);
 if(bSpinStrike)ResidentPower*=1.20f*(1.f+Bonus(Skill::Whirlwind));
 if(bSwordThrust)ResidentPower*=1.f+Bonus(Skill::Thrust);
 if(SwordComboStep>1)ResidentPower*=1.f+(SwordComboStep-1)*Bonus(Skill::Combo);
 const bool bPunch=!bSpinStrike && StrikeWeapon==ECryptWeapon::Unarmed;
 const double Arc=bSpinStrike?-1.:bSwordThrust?.88:bPunch?.77:.25;
 if(TownCombat::Strike(this,GetActorLocation(),GetActorForwardVector(),bPunch?130.:Reach,Arc,
                       ResidentPower,ECryptDamage::Physical,bSpinStrike))bStrikeResolved=true;
}

void ACryptHero::UpdateStrike(float DeltaSeconds)
{
 if(StrikeDuration<=0.f)
 {
  bSpinStrike=false;
  return;
 }
 const float PreviousPhase=FMath::Clamp(StrikeAge/StrikeDuration,0.f,1.f);
 StrikeAge+=DeltaSeconds;
 if(SkillStrike.active()){UpdateSkillStrike();return;}
 const float Phase=FMath::Clamp(StrikeAge/StrikeDuration,0.f,1.f);
 if(bSpinStrike)
 {
  const float Turn=FMath::SmoothStep(.12f,.88f,Phase);
  const float PreviousTurn=FMath::SmoothStep(.12f,.88f,PreviousPhase);
  AddActorWorldRotation(FRotator(0.f,360.f*(Turn-PreviousTurn),0.f));
 }
 const bool bTrackedPunch=!bSpinStrike && StrikeWeapon==ECryptWeapon::Unarmed && !GripBone.IsNone();
 if(!bStrikeResolved)
 {
  if(bTrackedPunch)
  {
   // Sample the extension/contact window instead of a single animation frame.
   if(Phase>=.30f && PreviousPhase<=.64f) ResolveStrike();
  }
  else if(Phase>=(bSpinStrike?.46f:bSwordThrust?.43f:.42f))
  {
   bStrikeResolved=true;
   ResolveStrike();
  }
 }
 if(Phase>=1.f)
 {
  StrikeDuration=0.f;
  StrikeTrail.Reset();
  if(!QueuedSwordModes.IsEmpty() && SwordComboStep<3 && EquippedWeapon==ECryptWeapon::Sword && !bSpinStrike && !bInventoryOpen && !IsSeated() && !bSwimmingPool && Health>0.f && Stamina>=10.f*(1.f-Bonus(CryptSkills::Id::Technique)))
  {
   const bool bNextFullSwing=QueuedSwordModes[0];
   QueuedSwordModes.RemoveAt(0);
   AttackCooldown=0.f;
   StartStrike(false,true,bNextFullSwing);
   return;
  }
  QueuedSwordModes.Reset();
  SwordComboStep=0;
  return;
 }
 if(bSwordThrust || Phase<.24f || Phase>.66f) { StrikeTrail.Reset(); return; }
 TrailSampleTime+=DeltaSeconds;
 if(TrailSampleTime<.024f && !StrikeTrail.IsEmpty()) return;
 TrailSampleTime=0.f;
 const bool bArmed=StrikeWeapon!=ECryptWeapon::Unarmed;
 const FVector Wrist=GripBone.IsNone()
  ? GetActorTransform().TransformPosition(FVector(22,38,12))
  : GetMesh()->GetSocketLocation(GripBone);
 FVector End=Wrist;
 if(bArmed && EquippedWeapon==StrikeWeapon)
 {
  if(StrikeWeapon==ECryptWeapon::Sword && SwordBlade)
   End=SwordBlade->GetComponentTransform().TransformPosition(FVector(0,0,88));
  else
   End=WeaponHead->GetComponentLocation()+WeaponHead->GetUpVector()*(50.f*WeaponHead->GetComponentScale().Z);
 }
 else if(!GripBone.IsNone() && GetMesh()->DoesSocketExist(TEXT("forearm_R")))
 {
  const FVector Forearm=GetMesh()->GetSocketLocation(TEXT("forearm_R"));
  End=Wrist+(Wrist-Forearm).GetSafeNormal()*12.f;
 }
 // Discard stale or discontinuous samples rather than drawing long screen-space spikes.
 if(End.ContainsNaN() || FVector::DistSquared(End,Wrist)>FMath::Square(110.f)) { StrikeTrail.Reset(); return; }
 if(!StrikeTrail.IsEmpty() && FVector::DistSquared(StrikeTrail.Last(),End)>FMath::Square(55.f)) StrikeTrail.Reset();
 StrikeTrail.Add(End);
 if(StrikeTrail.Num()>4) StrikeTrail.RemoveAt(0);
}

float ACryptHero::GetStrikeStrength() const
{
 if(StrikeDuration<=0.f) return 0.f;
 return 1.f-FMath::SmoothStep(.62f,1.f,StrikeAge/StrikeDuration);
}

ACryptTownActor* ACryptHero::GetInteractionTarget() const
{
 ACryptTownActor* Nearest=nullptr;
 double Closest=FMath::Square(325.0);
 for(TActorIterator<ACryptTownActor> It(GetWorld());It;++It)
 {
  if(It->QuestIndex<0 || It->QuestIndex>=CryptQuests::Count || It->bCollected || TownCombat::Down(*It)) continue;
  if(!It->bQuestGiver && It->QuestIndex!=1 && QuestState[It->QuestIndex]!=1) continue;
  const double Distance=FVector::DistSquared(GetActorLocation(),It->GetActorLocation());
  if(Distance<Closest)
  {
   Closest=Distance;
   Nearest=*It;
  }
 }
 return Nearest;
}

FString ACryptHero::GetInteractionLabel() const
{
 using HorseChoice=StableTrade::Action;
 switch(HorseAction())
 {
  case HorseChoice::Offer:return TEXT("Buy a riding horse / 20 gold");
  case HorseChoice::Confirm:return TEXT("Confirm purchase / 20 gold");
  case HorseChoice::Short:return TEXT("Horse costs 20 gold");
  case HorseChoice::Collect:return TEXT("Collect your horse / Free");
  case HorseChoice::Mount:return TEXT("Mount your horse");
  case HorseChoice::Dismount:return TEXT("Dismount on open ground");
  case HorseChoice::None:break;
 }
 if(IsRiding())return {};
 if(!IsSeated() && !IsClimbingStern() && !IsSailing() && !bSwimmingPool && !bBowAiming && !bInventoryOpen)
 {
  const int32 Desk=GuildHall::Nearest(GetActorLocation());
  if(Desk!=INDEX_NONE)return FString::Printf(TEXT("Guild jobs  /  %s"),GuildHall::Clerk(Desk));
 }
 if(IsClimbingStern())return TEXT("Let go of rope ladder");
 if(NearbyStern()!=INDEX_NONE)
 {
  if(!bSwimmingPool)return TEXT("Climb down to the water");
  return FString::Printf(TEXT("Climb quietly  /  Balance %d%%"),SternBoarding::chance(GetTraining()));
 }
 if(NearCellStone()) return TEXT("Push loose stone");
 if(RavenLiftStop()!=INDEX_NONE) return TEXT("Castle lift  /  Bridges");
 if(Inn.busy())return {};
 const int32 Here=InnTarget();
 if(Here==StagStay::Desk)return Inn.booked()?TEXT("Speak to innkeeper"):TEXT("Rent a room");
 if(StagStay::valid(Here))
 {
  if(!Inn.booked())return TEXT("Ask about this bed");
  if(Here!=Inn.key)return FString::Printf(TEXT("Your key fits room %s"),RoomName(Inn.key));
  return FString::Printf(TEXT("Sleep in room %s"),RoomName(Here));
 }
 if(bWatchingStage) return TEXT("Stand up");
 if(FindAudienceSeat()) return TEXT("Sit and watch the stage");
 if(bPokerOpen) return bDiceGame?TEXT("Leave Crown Dice"):TEXT("Leave poker");
 if(const auto* Seat=FindPokerSeat()) return Seat->ActorHasTag(TEXT("GildedCrownDiceSeat"))?TEXT("Join Crown Dice (free)"):TEXT("Sit at poker table (50 gold)");
 if(IsCrewHelm()) return TEXT("Helm  /  Interact at a pier to dock");
 if(IsSailing()) return bGuestSession?TEXT("Gunner  /  Fire left or right"):TEXT("Dock near a pier | fire left or right");
 if(const auto* Vessel=FindBoardableShip())
 {
  if(bGuestSession)return TEXT("Host boards to sail together");
  if(Vessel->GetActorScale3D().X>1.)return bCoopActive?TEXT("Board pirate ship together"):TEXT("Board pirate flagship");
  return bCoopActive?TEXT("Board together  /  You steer"):TEXT("Board sailing ship");
 }
 if(const AActor* Seal=FindSecret())
 {
  if(Seal->ActorHasTag(TEXT("CastleHiddenFloor")))
   return BombCount>0?TEXT("Blast floor (1 bomb)"):TEXT("Cracked floor needs a bomb");
  return BombCount>0?TEXT("Push stone or use bomb"):TEXT("Push loose stone");
 }
 const FString Gathering=GatherLabel();
 if(!Gathering.IsEmpty()) return Gathering;
 bool Reagents=false;
 if(FindMerchant(&Reagents)!=INDEX_NONE) return Reagents?TEXT("Buy herbs / trade"):TEXT("Trade with merchant");
 if(const ACryptTownActor* Target=GetInteractionTarget())
 {
  if(!Target->bQuestGiver && Target->QuestIndex==1) return TEXT("Gather chamomile");
  return Target->bQuestGiver ? FString(CryptQuests::Data[Target->QuestIndex].Giver) : FString(TEXT("Inspect objective"));
 }
 return {};
}

FString ACryptHero::GetQuestJournal() const
{
 FString Journal;
 for(int32 Index=0;Index<CryptQuests::Count;++Index)
 {
  const auto& Quest=CryptQuests::Data[Index];
  if(QuestState[Index]==1)
  {
   if(QuestProgress[Index]>=Quest.Target)
    Journal+=FString::Printf(TEXT("%s  /  Return to %s\n"),Quest.Title,*JobReturnName(Index));
   else
    Journal+=FString::Printf(TEXT("%s  /  %s (%d/%d)\n"),Quest.Giver,Quest.Objective,QuestProgress[Index],Quest.Target);
  }
  else if(QuestState[Index]==2)
   Journal+=FString::Printf(TEXT("%s: complete\n"),Quest.Title);
 }
 return Journal.IsEmpty() ? FString(TEXT("Visit the guild hall or talk to a quest giver.")) : Journal;
}

// A visit by ladder stays separate from piloting, including on the guest.
// Coordinates always use the actual current hull transform, not a berth or
// a frozen start position. Only the wet approach can start a new visit.
int32 ACryptHero::NearbyStern() const
{
 if(IsRiding() || IsSailing() || IsClimbingStern() || Health<=0.f || bCoopProxy ||
    IsSeated() || bBowAiming || IsPreviewingSkill() || StrikeDuration>0.f ||
    (!bSwimmingPool && !SternVisit.active()))return INDEX_NONE;
 const auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 if(!Mode)return INDEX_NONE;
 const auto* Body=GetCapsuleComponent();
 const double Half=Body->GetScaledCapsuleHalfHeight(),Radius=Body->GetScaledCapsuleRadius();
 double Best=TNumericLimits<double>::Max();
 int32 Nearest=INDEX_NONE;
 if(Mode->Fleet.Num()!=FleetPlan::Merchant)return INDEX_NONE;
 for(int32 Slot=0;Slot<=FleetPlan::Merchant;++Slot)
 {
  auto* Hull=Mode->BoardingHull(Slot);
  if(!Hull || (SternVisit.active() && Hull!=SternVessel.Get()))continue;
  const auto Pose=Hull->GetActorTransform();
  const double Size=Pose.GetScale3D().X;
  const auto End=FleetPlan::LadderPath(Slot,bSwimmingPool?0.:1.,Size,Half,Radius);
  const FVector Rel=(Pose.InverseTransformPosition(GetActorLocation())-FVector(End.x,End.y,End.z))*Size;
  const bool bReachable=bSwimmingPool?SternBoarding::atFoot(Rel.X,Rel.Y,Rel.Z):
    GetCharacterMovement()->IsMovingOnGround() && SternBoarding::atHead(Rel.X,Rel.Y,Rel.Z);
  if(!bReachable)continue;
  if(Rel.SizeSquared()<Best){Nearest=Slot;Best=Rel.SizeSquared();}
 }
 return Nearest;
}

void ACryptHero::BeginSternClimb(int32 Slot)
{
 const auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 if(!Mode)return;
 auto* Hull=Mode->BoardingHull(Slot);
 if(!Hull)return;
 SternStart=Hull->GetActorTransform().InverseTransformPosition(GetActorLocation());
 SternLast=GetActorLocation();
 SternVessel=Hull;
 const int32 SkillRoll=bSwimmingPool?FMath::RandRange(1,100):0;
 SternVisit.start(Slot,bSwimmingPool,SternBoarding::chance(GetTraining()),SkillRoll);
 CancelSwordInput();
 MapGesture.interrupt(FPlatformTime::Seconds());
 StopJumping();
 SetBase(nullptr);
 GetCharacterMovement()->StopMovementImmediately();
 GetCharacterMovement()->DisableMovement();
 ConsumeMovementInputVector();
 MoveAxes=FVector2D::ZeroVector;
 TravelView.reset();
 if(Controller)Controller->SetControlRotation(FRotator(-12.,Hull->GetActorRotation().Yaw,0.));
 bSwimmingPool=false;
 SwimBurstTime=SwimBurstCooldown=SwimDepthInput=OceanActionTime=0.f;
}

float ACryptHero::SternClimbPhase() const
{
 const auto* Hull=SternVessel.Get();
 if(!IsClimbingStern() || !Hull || SternVisit.slot==INDEX_NONE)return 0.f;
 const double Top=Hull->GetActorLocation().Z+FleetPlan::Stern(SternVisit.slot)*Hull->GetActorScale3D().Z-15.;
 return float((GetActorLocation().Z-Top)*PI/FleetPlan::LadderRungStep(SternVisit.slot));
}

float ACryptHero::SternClimbWeight() const
{
 if(!IsClimbingStern())return 0.f;
 if(bCoopProxy)return 1.f;
 return float(SternVisit.grip()*FMath::Clamp((1.-SternVisit.progress)/(1.-FleetPlan::LadderRiseEnd),0.,1.));
}

void ACryptHero::LeaveStern()
{
 if(!SternVisit.active())return;
 if(IsClimbingStern())
 {
  ConsumeMovementInputVector();
  GetCharacterMovement()->SetMovementMode(MOVE_Falling);
 }
 SternVisit.clear();
 SternVessel.Reset();
}

void ACryptHero::UpdateSternClimb(float DeltaSeconds)
{
 if(!SternVisit.active())return;
 auto* Hull=SternVessel.Get();
 if(!Hull || IsSailing() || Health<=0.f){LeaveStern();return;}
 const auto Pose=Hull->GetActorTransform();
 if(!IsClimbingStern())
 {
  // CharacterMovement carries walking passengers on the movable deck
  // boxes. Never apply the ship transform twice or pin their feet in place.
  const auto* Base=GetMovementBase();
  const FVector Local=Pose.InverseTransformPosition(GetActorLocation());
  if((Base && Base->GetOwner()!=Hull) || Local.Z<FleetPlan::Deck-5. ||
     FMath::Abs(Local.Y)>315. || FMath::Abs(Local.X)>980.)LeaveStern();
  return;
 }
 if(!GetActorLocation().Equals(SternLast,5.)){LeaveStern();return;} // external teleport
 const auto* Body=GetCapsuleComponent();
 const double Size=Pose.GetScale3D().X;
 SternVisit.advance(DeltaSeconds,FleetPlan::LadderTime(SternVisit.slot,Size));
 const auto P=FleetPlan::LadderPath(SternVisit.slot,SternVisit.progress,Size,
    Body->GetScaledCapsuleHalfHeight(),Body->GetScaledCapsuleRadius());
 const FVector Destination=Pose.TransformPosition(FMath::Lerp(SternStart,FVector(P.x,P.y,P.z),SternVisit.grip()));
 // Don't force the capsule through a dock, another climber or an obstruction.
 if(!ClearHeroCapsule(this,Destination)){LeaveStern();return;}
 SternLast=Destination;
 SetActorLocationAndRotation(Destination,Hull->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
 if(!SternVisit.arrived())return;
 if(SternVisit.direction<0)
 {
  const bool bSlipped=SternVisit.slipping();
  LeaveStern(); // Swimming resumes at the waterline without a fall or alarm.
  if(bSlipped)AppendEvent(TEXT("You lost your grip. Try again or train Balance in Melee."));
  return;
 }
 FHitResult Floor;
 const FCollisionQueryParams Query(SCENE_QUERY_STAT(SternLanding),false,this);
 if(!GetWorld()->LineTraceSingleByChannel(Floor,Destination,
    Destination-FVector(0.,0.,Body->GetScaledCapsuleHalfHeight()+8.),ECC_Visibility,Query) ||
    Floor.GetActor()!=Hull || Floor.ImpactNormal.Z<.75){LeaveStern();return;}
 SternVisit.land();
 GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 SetBase(Floor.GetComponent());
 AppendEvent(TEXT("Aboard quietly. Return to the stern ladder to climb down."));
}

AActor* ACryptHero::FindBoardableShip() const
{
 if(SternVisit.active())return nullptr;
 const FVector Position=GetActorLocation();
 if(Frontier::CoastDistance({Position.X,Position.Y})<-12000. ||
    FMath::Abs(Position.Z-CryptWorld::SeaLevel)>400.) return nullptr;
 AActor* Nearest=nullptr;
 double Closest=1.;
 const auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 if(!Mode)return nullptr;
 for(const auto& Entry:Mode->Fleet)
 {
  AActor* Ship=Entry.Ship.Get();
  if(!Ship)continue;
  // Reserve the water at the stern for the rope. A swimmer tapping just
  // after it moves out of reach must not accidentally take the helm.
  // Pier boarding and the original broadside approach are unchanged.
  if(bSwimmingPool && Ship->GetActorTransform().InverseTransformPosition(Position).X<-650.)continue;
  const double Distance=FVector::DistSquared2D(Position,Ship->GetActorLocation())/
    FMath::Square(CrewPlan::reach(Ship->GetActorScale3D().X));
  if(Distance>=Closest) continue;
  Nearest=Ship;
  Closest=Distance;
 }
 return Nearest;
}

bool ACryptHero::InteractWithShip()
{
 using namespace CryptWorld;
 if(bGuestSession)
 {
  if(!IsSailing() && !FindBoardableShip())return false;
  AppendEvent(IsSailing()?TEXT("Your captain steers and docks. You control both sides."):TEXT("Ask your captain to board."));
  return true;
 }
 if(auto* Ship=SailingShip.Get())
 {
  const double HullScale=Ship->GetActorScale3D().X;
  int32 DockIndex=INDEX_NONE;
  double Closest=FMath::Square(2400.+(HullScale-1.)*1050.);
  for(int32 Index=0;Index<DockCount;++Index)
  {
   const double Distance=FVector::DistSquared2D(Ship->GetActorLocation(),ShipBerth(Index,HullScale));
   if(Distance>=Closest) continue;
   Closest=Distance;
   DockIndex=Index;
  }
  if(DockIndex==INDEX_NONE)
  {
   AppendEvent(TEXT("Sail closer to a pier before docking."));
   return true;
  }
  Ship->SetActorLocationAndRotation(ShipBerth(DockIndex,HullScale),DockDirection(DockIndex).Rotation());
  LandCrew(DockIndex);
  return true;
 }
 AActor* Ship=FindBoardableShip();
 if(!Ship) return false;
 Embarkation=Ship->GetActorTransform();
 bWasClaimed=Ship->ActorHasTag(TEXT("ClaimedShip"));
 Ship->Tags.AddUnique(TEXT("ClaimedShip"));
 TakeStation(Ship);
 return true;
}

int32 ACryptHero::SailingIndex() const
{
 if(!IsSailing())return INDEX_NONE;
 if(const auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>())
  for(int32 I=0;I<Mode->Fleet.Num();++I)
   if(Mode->Fleet[I].Ship.Get()==SailingShip.Get()) return I;
 return INDEX_NONE;
}

void ACryptHero::TakeStation(AActor* Ship)
{
 StableHorse();
 LeaveStern();
 Guns.reset();
 LastPier=INDEX_NONE;
 EndBowAim(false);
 CancelSwordInput();
 ResetSkillStrike();
 TravelView.reset();
 SetBase(nullptr);
 SailingShip=Ship;
 if(Controller) Controller->SetControlRotation(FRotator(-53.,Ship->GetActorRotation().Yaw,0.));
 SailThrottle=HelmInput=ShipSpeed=0.f;
 bSwimmingPool=false;
 SwimBurstTime=SwimBurstCooldown=0.f;
 StopJumping();
 GetCharacterMovement()->StopMovementImmediately();
 GetCharacterMovement()->DisableMovement();
 PlaceCrew();
 if(bGuestSession)AppendEvent(TEXT("Gunner. Choose left or right. The captain steers."));
 else AppendEvent(bCoopActive?TEXT("You steer. Your partner fires both sides. Interact at a pier to dock."):
                  TEXT("Left stick steers. Fire left or right. Interact at a pier to dock."));
}

void ACryptHero::LandCrew(int32 Pier)
{
 using namespace CryptWorld;
 if(Pier<0 || Pier>=DockCount)return;
 Guns.reset();
 LastPier=Pier;
 SailingShip.Reset();
 bPartnerOnDeck=false;
 SailThrottle=HelmInput=ShipSpeed=0.f;
 MoveAxes=FVector2D::ZeroVector;
 const auto Out=DockDirection(Pier);
 const auto Landing=DockEnd(Pier)-Out*210.+FVector(-Out.Y,Out.X,0.)*(bGuestSession?115.:0.)+FVector(0.,0.,130.);
 SetActorLocation(Landing,false,nullptr,ETeleportType::TeleportPhysics);
 if(Controller)Controller->SetControlRotation(FRotator(-16.,(-Out).Rotation().Yaw,0.));
 GetCharacterMovement()->SetMovementMode(MOVE_Falling);
 AppendEvent(FString::Printf(TEXT("Docked at %s."),*DockName(Pier)));
}

void ACryptHero::PlaceCrew()
{
 const auto* Vessel=SailingShip.Get();
 if(!Vessel)return;
 const auto At=[&](bool bGunner)
 {
  return Vessel->GetActorTransform().TransformPosition(FVector(CrewPlan::station(bGunner),0.,FleetPlan::Deck))+
   FVector(0.,0.,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.);
 };
 SetActorLocationAndRotation(At(bGuestSession),Vessel->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
 if(auto* Other=CoopPartner.Get(); Other && bPartnerOnDeck)
  Other->SetActorLocationAndRotation(At(!bGuestSession),Vessel->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
}

void ACryptHero::UpdateSailing(float DeltaSeconds)
{
 auto* Ship=SailingShip.Get();
 if(!Ship) return;
 using namespace CryptWorld;
 if(bInventoryOpen || bSpellBookOpen || bReagentShop) SailThrottle=HelmInput=0.f;
 FRotator Heading=Ship->GetActorRotation();
 const double HullScale=Ship->GetActorScale3D().X;
 const double HelmDelta=bGuestSession?FRotator::NormalizeAxis(RemoteHeading-Heading.Yaw)*FMath::Min(1.f,DeltaSeconds*18.f):
                         HelmInput*38.f*DeltaSeconds;
 Heading.Yaw+=HelmDelta;
 // Carry the chosen broadside view through turns. Keep the control pitch
 // at the same limits as the orbit so the view stick has no dead travel.
 if(Controller && !bBowAiming)
 {
  FRotator PilotLook=GetControlRotation().GetNormalized();
  PilotLook.Yaw=FRotator::NormalizeAxis(PilotLook.Yaw+HelmDelta);
  PilotLook.Pitch=FMath::Clamp(PilotLook.Pitch,-65.,-10.);
  PilotLook.Roll=0.;
  Controller->SetControlRotation(PilotLook);
 }
 if(bGuestSession)
 {
  const FVector Here=Ship->GetActorLocation();
  const FVector To=FVector::DistSquared(Here,RemoteHull)>FMath::Square(1100.)?RemoteHull:
                   FMath::VInterpTo(Here,RemoteHull,DeltaSeconds,18.f);
  Ship->SetActorLocationAndRotation(To,Heading,false,nullptr,ETeleportType::TeleportPhysics);
  PlaceCrew();
  return;
 }
 const double TargetSpeed=SailThrottle>=0.f?SailThrottle*2080.f:SailThrottle*650.f;
 ShipSpeed=FMath::FInterpTo(ShipSpeed,static_cast<float>(TargetSpeed),DeltaSeconds,1.35f);
 const FVector Current=Ship->GetActorLocation();
 const FVector Direction=Heading.Vector();
 FVector Next=Current+Direction*ShipSpeed*DeltaSeconds;
 const FVector Keel=Next+Direction*((ShipSpeed>=0.f?850.:-850.)*HullScale);
 // Sailing is kinematic. Sweep the beam at the waterline as well as
 // checking seabed depth, so a lone rock or another hull stops the ship.
 FCollisionQueryParams HullQuery(SCENE_QUERY_STAT(SailingHull),false,this);
 HullQuery.AddIgnoredActor(Ship);
 FHitResult Hazard;
 const FVector Waterline(0.,0.,46.);
 const bool bObstructed=FMath::Abs(ShipSpeed)>1.f && GetWorld()->SweepSingleByChannel(
  Hazard,Current+Waterline,Next+Waterline,Heading.Quaternion(),ECC_Visibility,
  FCollisionShape::MakeBox(FVector(855.,215.,72.)*HullScale),HullQuery) &&
  (!Hazard.bStartPenetrating || FVector::DotProduct(Hazard.Normal,Next-Current)<0.);
 if(bObstructed || !Frontier::Inside({Next.X,Next.Y},1450.*HullScale) ||
    CryptDungeons::GetGroundHeight(Keel.X,Keel.Y)>SeaLevel-125.f*HullScale)
 {
  Next=Current;
  ShipSpeed=0.f;
 }
 Next.Z=SeaLevel;
 Ship->SetActorLocationAndRotation(Next,Heading);
 PlaceCrew();
}

int32 ACryptHero::RavenLiftStop() const
{
 const FVector At=GetActorLocation();
 return RavenTravel::AtLift(At.X,At.Y,At.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ACryptHero::SetLiftMenu(bool bOpen)
{
 if(bOpen==bRavenLiftOpen)return;
 bRavenLiftOpen=bOpen;
 MapGesture.interrupt(FPlatformTime::Seconds());
 if(bOpen)
 {
  CancelSwordInput();
  EndBowAim(false);
  StopJumping();
  MoveAxes=FVector2D::ZeroVector;
  ConsumeMovementInputVector();
  GetCharacterMovement()->StopMovementImmediately();
 }
 if(auto* PC=Cast<APlayerController>(GetController()))
  PC->SetVirtualJoystickVisibility(!MenuOpen() && !bOpen && !bInventoryOpen);
}

void ACryptHero::ChooseLiftStop(int32 Index)
{
 if(!bRavenLiftOpen || Index<0)return;
 const int32 From=RavenLiftStop();
 SetLiftMenu(false);
 if(From==INDEX_NONE || Index>=RavenTravel::Count || From==Index || Health<=0.f)return;
 const auto& Stop=RavenCitadel::LiftStops[Index];
 const FVector Pad(Stop.x,Stop.y,Stop.z);
 FHitResult Hit;
 const FCollisionQueryParams Query(SCENE_QUERY_STAT(LiftArrival),false,this);
 const FVector Up(0,0,65.);
 if(!GetWorld()->LineTraceSingleByChannel(Hit,Pad+Up,Pad-Up,ECC_Visibility,Query) ||
    FMath::Abs(Hit.ImpactPoint.Z-Stop.z)>20. || Hit.ImpactNormal.Z<.88)
 {
  AppendEvent(TEXT("That lift landing is unavailable."));
  return;
 }
 const FVector Arrival=Hit.ImpactPoint+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+6.);
 const bool bBridgeStop=Stop.z==RavenCitadel::Inner::Walk || Stop.z==RavenCitadel::Walk;
 const FRotator Facing(0.,bBridgeStop?-90.:(Index==0?81.:180.),0.);
 if(!ClearHeroCapsule(this,Arrival) || !TeleportTo(Arrival,Facing,false,false))
 {
  AppendEvent(TEXT("The lift landing is blocked."));
  return;
 }
 StableHorse();
 SetBase(nullptr);
 TravelView.reset();
 GetCharacterMovement()->StopMovementImmediately();
 GetCharacterMovement()->SetMovementMode(MOVE_Falling);
 if(Controller)Controller->SetControlRotation(FRotator(-15.,Facing.Yaw,0.));
 Dialogue.Reset();
 DialogueTime=0.f;
 TickUndercroft();
 UpdateChart();
 AppendEvent(FString(TEXT("Ravenshollow / "))+UTF8_TO_TCHAR(Stop.name));
 if(bBridgeStop)AppendEvent(TEXT("Go west through the door, then turn left to the bridge."));
 if(Index==0)AppendEvent(TEXT("Go around the stone rail and down the prison stairs."));
}

void ACryptHero::ApplyCellState()
{
 if(auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>())
  Mode->SetPrisonState(Prison.locked,Prison.opened);
}

bool ACryptHero::NearCellStone() const
{
 const auto At=GetActorLocation();
 return !Prison.opened && RavenPrison::NearStone(At.X-CryptWorld::Castle.X,At.Y,
  At.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void ACryptHero::TickUndercroft()
{
 const FVector At=GetActorLocation();
 const double X=At.X-CryptWorld::Castle.X,Y=At.Y,Feet=At.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 if(bRavenLiftOpen && (RavenLiftStop()==INDEX_NONE || Health<=0.f))SetLiftMenu(false);
 const auto* Companion=Partner();
 const FVector Other=Companion?Companion->GetActorLocation():At;
 const double OtherX=Other.X-CryptWorld::Castle.X;
 const double OtherFeet=Other.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 if(!bGuestSession && Prison.update(RavenPrison::InCell(X,Y,Feet) || RavenPrison::InCell(OtherX,Other.Y,OtherFeet),
     RavenPrison::Trigger(X,Y,Feet) || RavenPrison::Trigger(OtherX,Other.Y,OtherFeet)))
 {
  ApplyCellState();
  if(Prison.locked)AppendEvent(TEXT("The bars slam shut. A draught stirs the loose stone."));
 }
 const bool bBelow=RavenCave::Inside(X,Y,At.Z);
 if(!bInEscapeCave && bBelow)AppendEvent(TEXT("The crystal caverns lead beyond the castle wall."));
 if(bInEscapeCave && !bBelow && Y<RavenCave::ExitY && Y>RavenCave::ExitY-700. && FMath::Abs(X)<600.)
  AppendEvent(TEXT("You emerge beyond Ravenshollow's walls."));
 if(bInEscapeCave && !bBelow && Y<RavenCave::ExitY && MapGesture.page==TravelMap::Page::Town)
  MapGesture.changeLevel(false,FPlatformTime::Seconds());
 bInEscapeCave=bBelow;
 bInPrison=RavenPrison::InPrison(X,Y,Feet);
 if(!bInPrison && !bInEscapeCave)
 {
  if(UndercroftLight)UndercroftLight->SetVisibility(false);
  return;
 }
 // A single local light keeps every bend visible on a phone, including
 // when the hero is locked in without an equipped torch.
 if(!UndercroftLight)
 {
  UndercroftLight=NewObject<UPointLightComponent>(this);
  AddInstanceComponent(UndercroftLight);
  UndercroftLight->SetupAttachment(GetRootComponent());
  UndercroftLight->SetMobility(EComponentMobility::Movable);
  UndercroftLight->SetCastShadows(false);
  UndercroftLight->SetAttenuationRadius(1570.f);
  UndercroftLight->RegisterComponent();
 }
 UndercroftLight->SetVisibility(true);
 UndercroftLight->SetLightColor(bBelow?FLinearColor(.42f,.84f,1.f):FLinearColor(1.f,.61f,.28f));
 UndercroftLight->SetIntensity(bBelow?8100.f:4300.f);
 UndercroftLight->SetWorldLocation(At+FVector(0,0,116.)+GetActorForwardVector()*48.);
}

void ACryptHero::Interact()
{
 if(MenuOpen() || bLeaving)return;
 if(GuildDesk!=INDEX_NONE){ChooseGuildJob(GuildSelection);return;}
 if(!bInventoryOpen && !bSpellBookOpen && !bReagentShop && !IsClimbingStern() && OpenGuild())return;
 if(!bInventoryOpen && !bSpellBookOpen && !bReagentShop && UseHorse())
 {
  if(IsRiding())CancelSwordInput();
  return;
 }
 if(IsRiding() && !bSpellBookOpen && !bReagentShop)return;
 if(IsClimbingStern()){LeaveStern();return;}
 if(!bInventoryOpen && !bSpellBookOpen && !bReagentShop)
 {
  const int32 SternSlot=NearbyStern();
  if(SternSlot!=INDEX_NONE){BeginSternClimb(SternSlot);return;}
 }
 if(bRavenLiftOpen) {SetLiftMenu(false);return;}
 if(!bInventoryOpen && !bSpellBookOpen && !bReagentShop && !IsSeated())
 {
  if(bGuestSession && NearCellStone()){SendVisit(CoopNet::Action::Stone);return;}
  if(Prison.push(NearCellStone()))
  {
   ApplyCellState();
   AppendEvent(TEXT("A passage opens beneath the cell. Follow the blue crystals."));
   return;
  }
  if(RavenLiftStop()!=INDEX_NONE){ SetLiftMenu(true);return; }
 }
 if(bSpellBookOpen || bReagentShop){CloseBook();return;}
 if(Inn.desk()){LeaveDesk();return;}
 if(Inn.sleeping() || InteractAtInn()) return;
 if(bWatchingStage){StandUpFromSeat();return;}
 if(bPokerOpen){LeavePoker();return;}
 if(auto* Seat=FindAudienceSeat())
 {
  // The theatre cushions are 7 cm higher than the card-table chairs.
  bWatchingStage=true;
  const double Lift=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+5.;
  SitDown(Seat->GetActorLocation()+FVector(0,0,Lift),Seat->GetActorRotation());
  return;
 }
 if(FindPokerSeat()){StartPoker();return;}
 if(InteractWithShip()) return;
 if(AActor* Secret=FindSecret())
 {
  if(Secret->ActorHasTag(TEXT("CastleHiddenFloor"))) { UseBomb(); return; }
  const int32 Door=FCString::Atoi(*Secret->Tags[1].ToString());
  if(bGuestSession){SendVisit(CoopNet::Action::Passage,Door);return;}
  OpenSecrets.Add(Door);
  Secret->SetActorHiddenInGame(true);
  Secret->SetActorEnableCollision(false);
  AppendEvent(TEXT("A hidden passage opens."));
  return;
 }
 if(GatherNearby()) return;
 const int32 Shop=FindMerchant(&bHerbVendor);
 if(Shop!=INDEX_NONE)
 {
  ToggleInventory();
  bInventoryOpen=true;
  bGearPage=true;
  MerchantId=Shop;
  StockIndex=0;
  if(HasHerbShop()) OpenReagents();
  return;
 }
 ACryptTownActor* Target=GetInteractionTarget();
 if(!Target)
 {
  Dialogue.Reset();
  return;
 }
 const int32 Index=Target->QuestIndex;
 if(bGuestSession)
 {
  if(Target->bQuestGiver)SendVisit(CoopNet::Action::Talk,Index);
  else SendVisit(CoopNet::Action::Collect,Target->ObjectiveId);
  return;
 }
 const auto& Quest=CryptQuests::Data[Index];
 if(!Target->bQuestGiver)
 {
  if(Index==1)
  {
   if(!Ingredients.canGather(Spellcraft::Chamomile)){Dialogue=TEXT("Chamomile pouch is full.");DialogueTime=2.f;return;}
   ++Ingredients.count[Spellcraft::Chamomile];
   AddExperience(Spellcraft::xp(Spellcraft::Chamomile));
   AppendEvent(TEXT("Chamomile +1  |  Spell book"));
  }
  QuestProgress[Index]=FMath::Min(QuestProgress[Index]+1,Quest.Target);
  Dialogue=FString::Printf(TEXT("%s (%d/%d)"),Quest.Objective,QuestProgress[Index],Quest.Target);
  Target->SetCollected(true);
 }
 else
 {
  PresentJob(Index,INDEX_NONE);
  return;
 }
 AppendEvent(Dialogue);
 DialogueTime=7.f;
}

void ACryptHero::DefeatedRoadRaider()
{
 QuestProgress[0]=FMath::Min(QuestProgress[0]+1,CryptQuests::Data[0].Target);
}

bool ACryptHero::OwnsWeapon(ECryptWeapon Weapon) const
{
 return (ActiveWeaponMask & (1<<static_cast<int32>(Weapon)))!=0;
}

void ACryptHero::EquipWeapon(ECryptWeapon Weapon)
{
 if(SkillStrike.active() || IsPreviewingSkill() || !OwnsWeapon(Weapon) || (StrikeDuration>0.f && !(EquippedWeapon==ECryptWeapon::Bow && Weapon==ECryptWeapon::Unarmed))) return;
 EndBowAim(false);
 LootWeapon=INDEX_NONE;
 CancelSwordInput();
 EquippedWeapon=Weapon;
 SwordComboStep=0;
 QueuedSwordModes.Reset();
 ChopTime=0.f;
 RefreshHandWeapon(Weapon);
}

void ACryptHero::RefreshHandWeapon(ECryptWeapon Weapon)
{
 if(Weapon!=ECryptWeapon::Bow) { if(BowVisual) BowVisual->SetVisibility(false); if(QuiverVisual) QuiverVisual->SetVisibility(false); }
 bSwordEquipped=Weapon==ECryptWeapon::Sword;
 const bool bArmed=Weapon!=ECryptWeapon::Unarmed && Weapon!=ECryptWeapon::Bow;
 if(SwordBlade) SwordBlade->SetVisibility(bSwordEquipped);
 for(UStaticMeshComponent* Part : {SwordVisual,WeaponHead,WeaponGrip})
  Part->SetVisibility(bArmed);
 if(bSwordEquipped)
 {
  // Every sword piece shares the same rigid hand transform. The solid core is
  // also visible on mobile if the thin procedural blade material fails to render.
  for(UStaticMeshComponent* Part : {SwordVisual,WeaponHead,WeaponGrip})
  {
   Part->AttachToComponent(SwordBlade,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
   Part->SetAbsolute(false,false,true);
   Part->SetRelativeRotation(FRotator::ZeroRotator);
  }
  SwordVisual->SetRelativeLocation(FVector(0,0,43));
  SwordVisual->SetWorldScale3D(FVector(.046,.016,.66));
  SwordVisual->SetMaterial(0,nullptr);
  WeaponHead->SetRelativeLocation(FVector(0,0,9));
  WeaponHead->SetWorldScale3D(FVector(.22,.045,.045));
  WeaponGrip->SetRelativeLocation(FVector(0,0,-2));
  WeaponGrip->SetWorldScale3D(FVector(.045,.045,.18));
  if(auto* Brass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_HeroSwordBrass.M_HeroSwordBrass"))) WeaponHead->SetMaterial(0,Brass);
  if(auto* Leather=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_HeroSwordGrip.M_HeroSwordGrip"))) WeaponGrip->SetMaterial(0,Leather);
  UpdateSwordVisual();
  return;
 }
 for(UStaticMeshComponent* Part : {SwordVisual,WeaponHead,WeaponGrip})
 {
  if(Part->GetAttachParent()==SwordBlade)
  {
   Part->AttachToComponent(GripBone.IsNone()?static_cast<USceneComponent*>(GetRootComponent()):static_cast<USceneComponent*>(GetMesh()),
     FAttachmentTransformRules::SnapToTargetNotIncludingScale,GripBone);
   Part->SetAbsolute(false,false,true);
  }
 }
 if(WeaponHead) WeaponHead->SetMaterial(0,nullptr);
 if(WeaponGrip) WeaponGrip->SetMaterial(0,nullptr);
 if(!bArmed) return;
 const bool bSpear=Weapon==ECryptWeapon::Spear;
 const bool bAxe=Weapon==ECryptWeapon::Axe;
 const FVector Anchor=SwordVisual->GetAttachParent()==GetRootComponent()?FVector(24,44,0):FVector::ZeroVector;
 // Relative attachment offsets follow the hand; world scale keeps real weapon sizes.
 const float ParentScale=FMath::Max(.001f,float(SwordVisual->GetAttachParent()->GetComponentScale().Z));
 const auto Place=[&](UStaticMeshComponent* Part,FVector Offset,FVector Scale,FRotator Rotation=FRotator::ZeroRotator)
 {
  Part->SetRelativeLocationAndRotation(Anchor+Offset/ParentScale,Rotation);
  Part->SetWorldScale3D(Scale);
 };
 Place(SwordVisual,FVector(0,0,bSpear?27.f:38.f),bSpear?FVector(.035,.035,1.65):FVector(.045,bAxe?.055:.105,bAxe?.75:.72));
 Place(WeaponHead,FVector(0,bAxe?10.f:0.f,bSpear?116.f:(bAxe?72.f:8.f)),
  bSpear?FVector(.035,.10,.22):(bAxe?FVector(.05,.30,.23):FVector(.09,.31,.055)),bSpear?FRotator(0,0,25):FRotator::ZeroRotator);
 Place(WeaponGrip,FVector(0,0,-3),FVector(.075,.075,.22));
}

void ACryptHero::EquipSword(bool bEquip)
{
 if(bEquip) ActiveWeaponMask|=1<<static_cast<int32>(ECryptWeapon::Sword);
 EquipWeapon(bEquip?ECryptWeapon::Sword:ECryptWeapon::Unarmed);
}

void ACryptHero::CycleWeapon()
{
 if(MenuOpen() || bLeaving)return;
 if(Inn.busy()) return;
 for(int32 Offset=1;Offset<=5;++Offset)
 {
  const auto Weapon=static_cast<ECryptWeapon>((static_cast<int32>(EquippedWeapon)+Offset)%5);
  if(OwnsWeapon(Weapon))
  {
   EquipWeapon(Weapon);
   return;
  }
 }
}

float ACryptHero::WeaponDamage() const
{
 return WeaponDamageFor(EquippedWeapon);
}

float ACryptHero::WeaponDamageFor(ECryptWeapon Weapon) const
{
 const float Base=Weapon==ECryptWeapon::Axe?29.f:Weapon==ECryptWeapon::Spear?21.f:
  Weapon==ECryptWeapon::Unarmed?13.f:24.f;
 using Skill=CryptSkills::Id;
 const auto Mastery=Weapon==ECryptWeapon::Axe?Skill::Axe:Weapon==ECryptWeapon::Spear?Skill::Spear:
  Weapon==ECryptWeapon::Unarmed?Skill::Fists:Weapon==ECryptWeapon::Bow?Skill::Bow:Skill::Sword;
 return ((Weapon==ECryptWeapon::Bow?22.f:Base)+(Weapon==EquippedWeapon?GearGrade(LootWeapon)*1.4f:0.f)+(Level-1)*.6f)
        *(1.f+Bonus(Mastery))*HeroClasses::power(HeroClassId,int32(Weapon));
}

float ACryptHero::WeaponReach() const
{
 return EquippedWeapon==ECryptWeapon::Spear?365.f:260.f;
}

namespace
{
 const TCHAR* SaveSlot=TEXT("MindControl_Adventure");
}

void ACryptHero::ChooseHeroClass(int32 Choice)
{
 using Starter=HeroClasses::Weapon;
 static_assert(int32(Starter::Fists)==int32(ECryptWeapon::Unarmed) &&
               int32(Starter::Sword)==int32(ECryptWeapon::Sword) &&
               int32(Starter::Axe)==int32(ECryptWeapon::Axe) &&
               int32(Starter::Spear)==int32(ECryptWeapon::Spear) &&
               int32(Starter::Bow)==int32(ECryptWeapon::Bow));
 if(!bHeroReady || bCoopProxy || bCoopActive || bGuestSession || bLeaving ||
    CoopMenu.Screen!=CoopUI::Page::Classes)return;
 if(!HeroClasses::choose(Choice,HeroClassId,bHasAdventure,Ingredients,Arrows[0],ActiveWeaponMask,SelectedSpell))return;
 const auto& Chosen=HeroClasses::get(HeroClassId);
 if(!bHasAdventure)EquipWeapon(static_cast<ECryptWeapon>(Chosen.weapon));
 AppendEvent(FString(UTF8_TO_TCHAR(Chosen.name))+TEXT("  /  ")+UTF8_TO_TCHAR(Chosen.perk));
 bPendingClassSave=true;
}

void ACryptHero::SaveProgress()
{
 if(bCoopProxy || bGuestSession || CoopMenu.IsOpen() || bLeaving)
 {
  if(bGuestSession) SaveStatus=TEXT("The host saves the shared world. Your solo game is unchanged.");
  return;
 }
 if(BurningBomb.IsValid())
 {
  SaveStatus=TEXT("Wait for the lit fuse before saving.");
  return;
 }
 if(bProtectSave)
 {
  SaveStatus=TEXT("Save unreadable. Original adventure protected.");
  return;
 }
 if(IsSeated())return;
 const FVector Position=GetActorLocation();
 const double FeetZ=Position.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const double Floor=CryptDungeons::GetGroundHeight(Position.X,Position.Y);
 const bool bSea=Floor<CryptWorld::SeaLevel-55.f && FeetZ<CryptWorld::SeaLevel+55.f;
 const bool bPool=CryptWorld::PoolRadius(Position.X,Position.Y)<1.02 &&
  Floor<CryptWorld::PoolSurface-35.f && FeetZ<CryptWorld::PoolSurface+55.f;
 const double CR=CryptWorld::CastleRadius(Position.X,Position.Y);
 const bool bMoat=CR>CryptWorld::MoatInner && CR<CryptWorld::MoatOuter && FeetZ<CryptWorld::MoatSurface+55;
 const bool bUnderground=RavenPrison::InPrison(Position.X-CryptWorld::Castle.X,Position.Y,FeetZ) ||
    RavenCave::Inside(Position.X-CryptWorld::Castle.X,Position.Y,Position.Z);
 if(Position.ContainsNaN() || (!bUnderground && (Position.Z < -1000.f || bMoat || bSea || bPool ||
    (CryptWorld::RavenWater(Position.X,Position.Y) && FeetZ<CryptWorld::RavenWaterZ+55))) ||
    CryptDungeons::ChartDungeon(Position)!=INDEX_NONE ||
    bSwimmingPool || SailingShip.IsValid() || SternVisit.active() ||
    !GetCharacterMovement()->IsMovingOnGround())
 {
  SaveStatus=TEXT("Save on dry surface ground. Previous save retained.");
  return;
 }
 auto* Save=Cast<UCryptSaveGame>(UGameplayStatics::CreateSaveGameObject(UCryptSaveGame::StaticClass()));
 if(!Save)
 {
  SaveStatus=TEXT("Could not create a save.");
  return;
 }
 Save->HeroLocation=GetActorLocation();
 Save->HeroClassId=HeroClassId;
 Save->SelectedSpellId=SelectedSpell;
 Save->HeroRotation=GetActorRotation();
 Save->ViewRotation=GetControlRotation();
 Save->Treasure=TreasureCount;
 Save->bOwnsHorse=HorseTrade.owned;
 if(const auto* Horse=PersonalHorse.Get(); Horse && HorseTrade.owned)
 {
  Save->bHorseOut=true;
  Save->bRiding=IsRiding();
  Save->HorseGround=Horse->GetActorLocation();
  Save->HorseYaw=Horse->GetActorRotation().Yaw;
 }
 Save->StagRoom=Inn.key;
 Save->SpellSupplies.Append(Ingredients.count,Spellcraft::PlantCount);
 Save->FieldMinutes=Ingredients.minutes;
 Save->GatherCooldowns=PickedUntil;
 Save->TrackedIngredient=TrackedPlant;
 Save->QuickSpellIds.Append(QuickSpells.ids,SpellShortcuts::Count);
 Save->BombCount=BombCount;
 Save->bCastlePassageOpen=bCastlePassageOpen;
 Save->bPrisonLocked=Prison.locked;
 Save->bPrisonStoneOpen=Prison.opened;
 Save->bBookshelfOpen=bBookshelfOpen;
 Save->bBookshelfGoldClaimed=bBookshelfGoldClaimed;
 Save->Version=10;
 Save->ChartTiles=ChartTiles;
 Save->OpenSecrets=OpenSecrets;
 Save->EventLog=EventLog;
 Save->Relics=Relics;
 Save->HeroLevel=Level;
 Save->HeroExperience=Experience;
 Save->CombatRanks.Append(Training.Ranks,CryptSkills::Count);
 Save->ArrowType=ArrowType;
 Save->Arrows.Append(Arrows,3);
 Save->LootWeapon=LootWeapon;
 Save->LootArmor=LootArmor;
 Save->HeroHealth=Health;
 Save->HeroStamina=Stamina;
 Save->HeroMana=Mana;
 Save->ClearedDungeons=int32(ClearedDungeons);
 Save->Weapons=ActiveWeaponMask;
 Save->Equipped=static_cast<uint8>(EquippedWeapon);
 Save->QuestStates.Append(QuestState,CryptQuests::Count);
 Save->JobOrigins.Append(JobOrigins,CryptQuests::Count);
 Save->QuestCounts.Append(QuestProgress,CryptQuests::Count);
 for(TActorIterator<ACryptTownActor> It(GetWorld());It;++It)
  if(It->ObjectiveId!=INDEX_NONE && It->bCollected) Save->CollectedObjectives.Add(It->ObjectiveId);
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  if(It->SaveId==INDEX_NONE) continue;
  Save->EnemyHealth.Add(It->SaveId,It->GetRemainingHealth());
  Save->EnemyLocations.Add(It->SaveId,It->GetActorLocation());
 }
 TownCombat::Save(GetWorld()->GetAuthGameMode<ACryptGameMode>(),Save);
 const bool bWritten=UGameplayStatics::SaveGameToSlot(Save,SaveSlot,0);
 if(bWritten){bHasAdventure=true;bPendingClassSave=false;}
 SaveStatus=bWritten?TEXT("Adventure saved."):TEXT("Could not write the save.");
}

void ACryptHero::ReturnVessel()
{
 LeaveStern();
 LastPier=INDEX_NONE;
 Guns.reset();
 ClearCannonballs();
 if(!IsSailing()) return;
 // Leave a piloted vessel where it was boarded so no berth is lost.
 if(auto* Ship=SailingShip.Get())
 {
  Ship->SetActorTransform(Embarkation,false,nullptr,ETeleportType::TeleportPhysics);
  if(!bWasClaimed) Ship->Tags.Remove(FName(TEXT("ClaimedShip")));
 }
 SailingShip.Reset();
 SailThrottle=HelmInput=ShipSpeed=0.f;
 GetCharacterMovement()->SetMovementMode(MOVE_Falling);
}

void ACryptHero::RestoreProgress()
{
 if(bHeroReady && CoopMenu.IsOpen())return;
 if(bCoopProxy || bCoopActive || bLeaving)
 {
  SaveStatus=TEXT("Leave co-op before loading your solo adventure.");
  return;
 }
 if(Inn.busy())return;
 EndBowAim(false);
 const auto* Save=Cast<UCryptSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlot,0));
 if(!Save)
 {
  SaveStatus=TEXT("No readable save was found.");
  return;
 }
 if((Save->Version<1 || Save->Version>10) || Save->QuestStates.Num()!=CryptQuests::Count ||
    (Save->HeroClassId!=INDEX_NONE && !HeroClasses::valid(Save->HeroClassId)) ||
    Save->QuestCounts.Num()!=CryptQuests::Count || Save->HeroLocation.ContainsNaN() ||
    Save->HeroRotation.ContainsNaN() || Save->ViewRotation.ContainsNaN())
 {
  SaveStatus=TEXT("This save cannot be restored.");
  return;
 }
 CloseGuild();
 // A fuse from the previous timeline cannot open a newly restored seal.
 if(auto* Bomb=BurningBomb.Get())Bomb->Destroy();
 BurningBomb.Reset();
 GuestBombSeal.Reset();
 // Only a validated save can replace the active mount. Old saves default to unowned.
 StableHorse();
 HorseTrade.owned=Save->bOwnsHorse;
 CancelSwordInput();
 EndBowAim(false);
 ReturnVessel();
 if(bSwimmingPool)
 {
  bSwimmingPool=false;
  SwimDepthInput=SwimBurstTime=SwimBurstCooldown=0.f;
  GetCharacterMovement()->SetMovementMode(MOVE_Falling);
 }
 FVector Requested=Save->Version<7?SafeInnSpawn(this):Save->HeroLocation;
 if(Save->Version<10 && Frontier::Extent({Requested.X,Requested.Y})>(Save->Version==9?Frontier::Core:50500.))
 {
  // Carry the hero with a moved island or pier, keeping their local offset.
  const Frontier::Point Prior{Requested.X,Requested.Y};
  Frontier::Point P=Save->Version==9?Frontier::FromBuild51(Prior):Frontier::LegacyPosition(Prior);
  const auto Beacon=Frontier::Isles[Frontier::BeaconIsle].center;
  if(Frontier::Span(P,Beacon)<800.) P={Beacon.x,Beacon.y-910.};
  Requested.X=P.x;
  Requested.Y=P.y;
  // On the last metres of a pier the seabed is below the deck.
  const double Surface=FMath::Max(Frontier::Sea+108.,CryptDungeons::GetGroundHeight(P.x,P.y));
  Requested.Z=Surface+GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+20.;
 }
 // A restored traveller can be kilometres beyond the current streaming ring.
 auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 // Apply both doors before checking a save in the breached wall.
 SetLiftMenu(false);
 Prison={Save->bPrisonLocked,Save->bPrisonStoneOpen};
 ApplyCellState();
 // Remove an already-breached slab before testing a save on its stairs.
 if(Mode)
  for(const auto& WeakSeal:Mode->PassageSeals)
   if(AActor* Seal=WeakSeal.Get())
   {
    const bool bOpen=Seal->ActorHasTag(TEXT("CastleHiddenFloor")) ? Save->bCastlePassageOpen :
     Seal->Tags.Num()>1 && Save->OpenSecrets.Contains(FCString::Atoi(*Seal->Tags[1].ToString()));
    Seal->SetActorHiddenInGame(bOpen);
    Seal->SetActorEnableCollision(!bOpen);
   }
 const bool bReady=Mode && Mode->PrepareFrontier(Requested);
 const bool bRecovered=!bReady || !ClearHeroCapsule(this,Requested) || !TeleportTo(Requested,Save->HeroRotation,false,false);
 if(bRecovered)
 {
  SetActorLocationAndRotation(SafeInnSpawn(this),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
  UE_LOG(LogTemp,Warning,TEXT("MindControl: obstructed save position recovered at inn; inventory retained"));
 }
 GetCharacterMovement()->StopMovementImmediately();
 TravelView.reset();
 StrikeDuration=0.f;
 ResetSkillStrike();
 PendingBlock=0.f;
 SkillDrag.cancel();
 SwordComboStep=0; QueuedSwordModes.Reset();
 StrikeTrail.Reset();
 AttackCooldown=0.f;
 OceanActionTime=0.f;
 if(AController* PC=GetController()) { FRotator View=bRecovered?FRotator(-15.f,GetActorRotation().Yaw,0.f):Save->ViewRotation.GetNormalized(); View.Pitch=FMath::ClampAngle(View.Pitch,-65.,65.); View.Roll=0; PC->SetControlRotation(View); }
 TreasureCount=FMath::Max(0,Save->Treasure);
 Inn.load(Save->StagRoom);
 if(bSpellBookOpen || bReagentShop)CloseBook();
 WardTime=SwiftTime=CleanTime=VeilTime=ChopTime=0.f;
 GetCharacterMovement()->MaxWalkSpeed=520.f;
 Ingredients.load(Save->SpellSupplies.GetData(),Save->SpellSupplies.Num(),Save->FieldMinutes);
 TrackedPlant=Spellcraft::valid(Save->TrackedIngredient)?Save->TrackedIngredient:INDEX_NONE;
 PickedUntil.Reset();
 GatheringWorld::Reset(GetWorld());
 for(const auto& Saved:Save->GatherCooldowns)
  if(Saved.Value>Ingredients.minutes && Saved.Value<=Ingredients.minutes+Spellcraft::Day &&
     GatheringWorld::Valid(GetWorld(),Saved.Key) && GatheringWorld::Harvest(GetWorld(),Saved.Key))
   PickedUntil.Add(Saved.Key,Saved.Value);
 UpdateField();
 BombCount=FMath::Clamp(Save->BombCount,0,999);
 bCastlePassageOpen=Save->bCastlePassageOpen;
 bBookshelfOpen=Save->bBookshelfOpen;
 bBookshelfGoldClaimed=Save->bBookshelfGoldClaimed;
 ChartTiles=Save->ChartTiles;
 OpenSecrets=Save->OpenSecrets;
 EventLog=Save->EventLog;
 Relics=Save->Relics;
 LogOffset=0;
 ChartIndex=INDEX_NONE;
 Health=Save->Version>=2 && FMath::IsFinite(Save->HeroHealth)?FMath::Clamp(Save->HeroHealth,1.f,100.f):100.f;
 Stamina=Save->Version>=2 && FMath::IsFinite(Save->HeroStamina)?FMath::Clamp(Save->HeroStamina,0.f,100.f):100.f;
 Mana=Save->Version>=2 && FMath::IsFinite(Save->HeroMana)?FMath::Clamp(Save->HeroMana,0.f,75.f):75.f;
 ClearedDungeons=Save->Version>=2?uint32(Save->ClearedDungeons)&1023u:0u;
 SpellCooldown=0.f;
 HurtCooldown=1.f;
 RecoveryDelay=0.f;
 CryptSkills::RestoreLevel(Level,Experience,Save->HeroLevel,Save->HeroExperience,Save->Version<8);
 HeroClassId=Save->HeroClassId;
 SelectedSpell=Spellcraft::known(Save->SelectedSpellId)?Save->SelectedSpellId:Spellcraft::Ember;
 QuickSpells.load(Save->QuickSpellIds.GetData(),Save->QuickSpellIds.Num(),Level);
 Training.Restore(Level,Save->CombatRanks.GetData(),Save->Version>=8?Save->CombatRanks.Num():0);
 ArrowType=FMath::Clamp(Save->ArrowType,0,2);
 if(Save->Arrows.Num()==3)
  for(int32 Index=0;Index<3;++Index) Arrows[Index]=FMath::Clamp(Save->Arrows[Index],0,999);
 else
 {
  Arrows[0]=30;
  Arrows[1]=10;
  Arrows[2]=10;
 }
 ActiveWeaponMask=(Save->Weapons&31)|17;
 EquipWeapon(ECryptWeapon::Unarmed);
 if(Save->Equipped<=static_cast<uint8>(ECryptWeapon::Bow))
  EquipWeapon(static_cast<ECryptWeapon>(Save->Equipped));
 LootWeapon=Relics.Contains(Save->LootWeapon)?Save->LootWeapon:INDEX_NONE;
 LootArmor=Relics.Contains(Save->LootArmor)?Save->LootArmor:INDEX_NONE;
 GearIndex=0;
 StockIndex=0;
 for(int32 Index=0;Index<CryptQuests::Count;++Index)
 {
  QuestState[Index]=FMath::Min<uint8>(Save->QuestStates[Index],2);
  const int32 Origin=Save->JobOrigins.IsValidIndex(Index)?int32(Save->JobOrigins[Index]):0;
  JobOrigins[Index]=QuestState[Index] && GuildHall::Valid(Origin-1)?uint8(Origin):0;
  QuestProgress[Index]=FMath::Clamp(Save->QuestCounts[Index],0,CryptQuests::Data[Index].Target);
 }
 for(TActorIterator<ACryptTownActor> It(GetWorld());It;++It)
  if(It->ObjectiveId!=INDEX_NONE) It->SetCollected(Save->CollectedObjectives.Contains(It->ObjectiveId));
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  const float* SavedEnemyHealth=Save->EnemyHealth.Find(It->SaveId);
  const FVector* Location=Save->EnemyLocations.Find(It->SaveId);
  if(SavedEnemyHealth && Location && FMath::IsFinite(*SavedEnemyHealth) && !Location->ContainsNaN())
   It->RestoreState(Save->Version==1?(*SavedEnemyHealth/3.f)*It->Stats().Health:*SavedEnemyHealth,Save->Version<5 && It->SaveId>=1000 ? It->GetActorLocation() : *Location);
 }
 TownCombat::Restore(GetWorld()->GetAuthGameMode<ACryptGameMode>(),Save);
 Dialogue.Reset();
 TickUndercroft();
 bHasAdventure=true;
 if(HorseTrade.owned && Save->bHorseOut && !bRecovered)
 {
  if(Save->bRiding)
  {
   // The capsule may have moved slightly when Unreal accepted the saved location.
   const FVector Feet=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
   if(DeliverHorse(Feet,GetActorRotation().Yaw))
   {
    SetRiding(true);
    UpdateHorse(0.f);
   }
  }
  else if(!Save->HorseGround.ContainsNaN() && FMath::IsFinite(Save->HorseYaw) &&
          Frontier::Inside({Save->HorseGround.X,Save->HorseGround.Y}))
   DeliverHorse(Save->HorseGround,Save->HorseYaw);
 }
 bProtectSave=bPendingClassSave=false;
 SaveStatus=TEXT("Adventure restored.");
}

void ACryptHero::GetQuestMapMarkers(TArray<FCryptQuestMarker>& Markers) const
{
 for(TActorIterator<ACryptTownActor> It(GetWorld());It;++It)
 {
  const int32 Index=It->QuestIndex;
  if(Index<0 || Index>=CryptQuests::Count || It->bCollected)continue;
  const auto Stage=JobStage(Index);
  if(!GuildJobs::marked(Stage,It->bQuestGiver))continue;
  FVector Pin=It->GetActorLocation();
  const int32 Issuer=int32(JobOrigins[Index])-1;
  if(Stage==GuildJobs::Return && GuildHall::Valid(Issuer))
  {
   // Hall geometry can be streamed out when the final objective is reached.
   const auto Site=GuildHall::Marker(Issuer);
   Pin=FVector(Site.x,Site.y,GuildHall::Location(Issuer).ground);
  }
  Markers.Add({Pin,Index,uint8(Stage)});
 }
 if(QuestState[0]==1 && QuestProgress[0]<CryptQuests::Data[0].Target)
  for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
   if(It->bRoadRaider && It->GetRemainingHealth()>0.f) Markers.Add({It->GetActorLocation(),0});
}

int32 ACryptHero::GetPackedObjectiveCount(int32 Index) const
{
 return Index>=0 && Index<CryptQuests::Count && QuestState[Index]==1?QuestProgress[Index]:0;
}

void ACryptHero::ToggleInventory()
{
 if(IsClimbingStern() || MenuOpen() || bLeaving)return;
 if(IsSeated() || IsPreviewingSkill()) return;
 if(bSpellBookOpen || bReagentShop){CloseBook();return;}
 SkillDrag.cancel();
 CancelSwordInput();
 EndBowAim(false);
 bInventoryOpen=!bInventoryOpen;
 SkillPage=SkillDetail=INDEX_NONE;
 bSatchelJournal=bGearPage=false;
 MapGesture.interrupt(FPlatformTime::Seconds());
 MerchantId=INDEX_NONE;
 InspectedItem.Reset();
 // The inn list occupies the former look stick area.
 if(auto* PC=Cast<APlayerController>(GetController())) PC->SetVirtualJoystickVisibility(!bInventoryOpen);
}

void ACryptHero::TravelToInn(int32 Destination)
{
 if(bCoopActive && IsSailing()){InspectedItem=TEXT("Dock together before travelling.");return;}
 if(!ShowsInnList() || Destination<0 || Destination>Frontier::Count ||
    IsSeated() || Health<=0.f || IsPreviewingSkill()) return;
 auto* World=GetWorld();
 auto* Mode=World->GetAuthGameMode<ACryptGameMode>();
 if(!Mode) return;
 const FVector Previous=GetActorLocation();
 FVector Start,Out;
 FString InnName;
 if(Destination==0)
 {
  Out=StagInn::Ready(World)?StagInn::Front:FVector(0,-1,0);
  Start=FVector(CryptWorld::InnX,CryptWorld::InnY,CryptWorld::InnGround)+Out*1010.;
  InnName=TEXT("Ravenshollow  /  The Stag Inn");
 }
 else
 {
  const int32 TownIndex=Destination-1;
  const auto Landing=Frontier::Borough::InnApproach(TownIndex);
  const auto Facing=Frontier::Borough::InnLot(TownIndex).front;
  Out=FVector(Facing.x,Facing.y,0.);
  Start=FVector(Landing.x,Landing.y,Frontier::TownZ);
  InnName=FString(UTF8_TO_TCHAR(Frontier::Towns[TownIndex].name))+TEXT(" Inn");
 }
 const FRotator Look=(-Out).Rotation();
 const double Half=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const FCollisionQueryParams Query(SCENE_QUERY_STAT(InnArrival),false,this);
 // A remote town can be many kilometres beyond the current streaming ring.
 // Build the destination first, then check the ground, headroom and capsule.
 bool bArrived=false;
 if(Mode->PrepareFrontier(Start))
 {
  for(double Step:{0.,110.,-105.,220.,345.})
  {
   const FVector Spot=Start+Out*Step;
   FHitResult FloorHit;
   if(!World->LineTraceSingleByChannel(FloorHit,Spot+FVector(0,0,85.),Spot-FVector(0,0,125.),
      ECC_Visibility,Query) || FloorHit.ImpactNormal.Z<.78 || FMath::Abs(FloorHit.ImpactPoint.Z-Spot.Z)>60.) continue;
   const FVector Feet=FloorHit.ImpactPoint+FVector(0,0,Half+5.);
   if(!ClearHeroCapsule(this,Feet) || !TeleportTo(Feet,Look,false,false)) continue;
   bArrived=true;
   break;
  }
 }
 if(!bArrived)
 {
  Mode->PrepareFrontier(Previous);
  InspectedItem=TEXT("Entrance blocked. Choose another inn.");
  return;
 }
 StableHorse();
 ReturnVessel();
 SailThrottle=HelmInput=ShipSpeed=SwimDepthInput=SwimBurstTime=SwimBurstCooldown=0.f;
 bSwimmingPool=false;
 OceanActionTime=StrikeDuration=PendingBlock=CombatEnemyTime=0.f;
 CombatEnemy.Reset();
 ResetSkillStrike();
 SwordComboStep=0;
 QueuedSwordModes.Reset();
 StrikeTrail.Reset();
 StopJumping();
 MoveAxes=FVector2D::ZeroVector;
 ConsumeMovementInputVector();
 SetBase(nullptr);
 GetCharacterMovement()->StopMovementImmediately();
 GetCharacterMovement()->SetMovementMode(MOVE_Falling);
 TravelView.reset();
 if(Controller) Controller->SetControlRotation(FRotator(-12.,Look.Yaw,0.));
 Dialogue.Reset();
 DialogueTime=0.f;
 ToggleInventory();
 TickUndercroft();
 // Carry a pinned chart to the destination without showing the old town.
 if(Destination!=0 && MapGesture.page==TravelMap::Page::Town)
  MapGesture.changeLevel(false,FPlatformTime::Seconds());
 UpdateChart();
 AppendEvent(FString(TEXT("Arrived at "))+InnName);
}

void ACryptHero::TouchPressed(ETouchIndex::Type FingerIndex,FVector Location)
{
 if(!PadCursor.pressed)PadCursor.active=false;
 PointerPressed(int32(FingerIndex),Location);
}

void ACryptHero::PointerPressed(int32 FingerIndex,FVector Location)
{
 if(!GEngine || !GEngine->GameViewport) return;
 FVector2D ViewSize;
 GEngine->GameViewport->GetViewportSize(ViewSize);
 if(ViewSize.X<=0 || ViewSize.Y<=0) return;
 const float W=ViewSize.X,H=ViewSize.Y;
 const FCryptHudLayout Layout(W,H);
 const FVector2D TouchPoint(Location.X,Location.Y);
 if(bLeaving)return;
 if(Realm.IsOpen())
 {
  HandleRealm(Realm.Press(FingerIndex,TouchPoint.X,TouchPoint.Y,W,H,FPlatformTime::Seconds()));
  return;
 }
 if(CoopPress(TouchPoint,W,H))return;
 if(GuildDesk!=INDEX_NONE)
 {
  ChooseGuildJob(GuildJobs::Board(W,H).choice(TouchPoint.X,TouchPoint.Y,CryptQuests::Count));
  return;
 }
 if(IsClimbingStern())
 {
  if(Layout.Hit(TouchPoint,Layout.Interact) || Layout.Hit(TouchPoint,Layout.Jump))LeaveStern();
  return;
 }
 if(IsPreviewingSkill() || SkillDrag.finger!=INDEX_NONE)return;
 if(bRavenLiftOpen)
 {
  ChooseLiftStop(RavenTravel::Panel(W,H).choice(TouchPoint.X,TouchPoint.Y));
  return;
 }
 if(Inn.sleeping())return;
 if(Inn.desk())
 {
  const StagStay::Ledger Page(W,H);
  for(int32 I=0;I<StagStay::Rooms;++I)
   if(Page.room(I).hit(Location.X,Location.Y)){Inn.selected=I;return;}
  if(Page.leave().hit(Location.X,Location.Y)) LeaveDesk();
  else if(Page.book().hit(Location.X,Location.Y)) ConfirmRoom();
  return;
 }
 if(bWatchingStage)
 {
  if(Layout.Hit(TouchPoint,Layout.Interact)) Interact();
  return;
 }
 if(bPokerOpen)
 {
  if(bDiceGame)
  {
   const float U=TouchPoint.X/W,V=TouchPoint.Y/H;
   const auto Random=[](int n){return FMath::RandRange(0,n-1);};
   if(CrownDice::leaveButton().hit(U,V)){LeavePoker();return;}
   if(CrownDice::rollButton().hit(U,V)){if(DiceGame.finished){DiceGame.start();RefreshCrownDiceMeshes();}else if(DiceGame.roll(Random))RefreshCrownDiceMeshes();return;}
   for(int i=0;i<5;++i)if(CrownDice::dieTarget(i).hit(U,V)){DiceGame.toggle(i);return;}
   for(int i=0;i<CrownDice::Categories;++i)if(CrownDice::category(i).hit(U,V)){if(DiceGame.score(i,Random))RefreshCrownDiceMeshes();return;}
   return;
  }
  const int32 AmountChoice=Layout.PokerRaiseChoice(TouchPoint,bPokerRaiseEntry);
  if(bPokerRaiseEntry || (CanPokerRaise() && AmountChoice!=INDEX_NONE))
  {
   if(AmountChoice!=INDEX_NONE) PokerRaiseInput(AmountChoice);
   return;
  }
  const int32 Choice=Layout.PokerChoice(TouchPoint);
  if(Choice!=INDEX_NONE) PokerAction(Choice);
  return;
 }
 if(bSpellBookOpen && bInspectPlant)
 {
  if(OrbitFinger!=INDEX_NONE)return;
  const auto Area=Grimoire::Layout(W,H).orbit();
  if(Area.hit(TouchPoint.X,TouchPoint.Y))
  {
   OrbitFinger=int32(FingerIndex);
   OrbitStart=TouchPoint;
   OrbitRate=PI/FMath::Max(1.f,FMath::Min(Area.w,Area.h));
   return;
  }
 }
 if(PressMap(int32(FingerIndex),TouchPoint,Layout))return;
 if(BeginSpellDrag(int32(FingerIndex),W,H,TouchPoint))return;
 if(HandleBookTouch(W,H,TouchPoint))return;
 if(!bInventoryOpen && !bBowAiming)
 {
  const int32 Quick=Layout.QuickChoice(TouchPoint);
  if(Quick!=INDEX_NONE)
  {
   const int32 Bound=QuickSpells.at(Quick);
   if(Spellcraft::known(Bound))
   {
    CastFormula(Bound);
    return;
   }
   if(Quick==6) EquipWeapon(EquippedWeapon==ECryptWeapon::Sword?ECryptWeapon::Unarmed:ECryptWeapon::Sword);
   else if(Quick==7) EquipWeapon(EquippedWeapon==ECryptWeapon::Bow?ECryptWeapon::Unarmed:ECryptWeapon::Bow);
   else if(Quick==8) UseBomb();
   else
   {
    ToggleInventory();
    if(Quick==1) bSatchelJournal=true;
    else if(Quick>=2)
    {
     const TCHAR* Labels[]={TEXT(""),TEXT(""),TEXT("Coin purse"),TEXT("Valley herbs"),TEXT("Lost crest"),TEXT("Pay chest")};
     InspectedItem=Labels[Quick];
    }
   }
   return;
  }
 }
 if(!bInventoryOpen && !bBowAiming)
 {
  if(IsSailing())
  {
   if(IsCoopGuest() && GunnerLoad::Switch(Layout.CastSpell.X,Layout.CastSpell.Y,Layout.Radius).hit(TouchPoint.X,TouchPoint.Y))
   {
    Guns.toggle();
    return;
   }
   const int32 Bank=Layout.Hit(TouchPoint,Layout.CastSpell)?-1:Layout.Hit(TouchPoint,Layout.Jump)?1:0;
   if(Bank)
   {
    if(IsCrewHelm())return;
    if(!IsCoopGuest() || Guns.press(Bank,int32(FingerIndex),TouchPoint.X,TouchPoint.Y,Layout.Radius,CannonReload(Bank)))
     FireBroadside(Bank);
    return;
   }
  }
  if(Layout.Hit(TouchPoint,Layout.Skill))
  {
   if(AssignedSkill()!=INDEX_NONE) StartSkillStrike();
   else { ToggleInventory(); if(bInventoryOpen) SkillPage=0; }
   return;
  }
  if(Layout.Hit(TouchPoint,Layout.CastSpell))
  {
   CastFormula(SelectedSpell);
   return;
  }
 }
 if(bBowAiming && !Layout.Hit(TouchPoint,Layout.Bag)) return;
 if(Layout.Hit(TouchPoint,Layout.Bag))
 {
  ToggleInventory();
  return;
 }
 if(bInventoryOpen)
 {
  if(ShowsInnList())
  {
   const int32 Destination=Layout.InnChoice(TouchPoint);
   if(Destination!=INDEX_NONE)
   {
    TravelToInn(Destination);
    return;
   }
  }
  if(SkillPage!=INDEX_NONE)
  {
   const bool MagicPage=SkillBook::isMagic(SkillBook::index(SkillPage,0));
   if(MagicPage && Layout.HitSpellBookShortcut(TouchPoint))
   {
    SelectedSpell=SkillBook::recipe(SkillDetail,SelectedSpell);
    bPlantPage=false;
    ToggleInventory();
    ToggleBook();
    return;
   }
   if(!MagicPage && Layout.Hit(TouchPoint,Layout.Skill))
   {
    SetAttackSlot({});
    return;
   }
   if(Layout.HitGear(TouchPoint,Layout.SkillBack()))
   {
    if(SkillDetail!=INDEX_NONE) SkillDetail=INDEX_NONE;
    else SkillPage=INDEX_NONE;
   }
   else if(IsSkillTrialAvailable() && Layout.HitSkillControl(TouchPoint,Layout.SkillTrialButton(),Layout.SkillTrialSize()))
    ToggleSkillTrial();
   else
   {
    for(int32 I=0;I<SkillBook::PageCount;++I)
     if(Layout.HitSchool(TouchPoint,I)) { SkillPage=I; SkillDetail=INDEX_NONE; return; }
    const bool InDetail=SkillDetail!=INDEX_NONE;
    const bool Trial=IsSkillTrial();
    SkillDragThreshold=FMath::Max(6.f,12.f*Layout.Scale);
    if(InDetail)
    {
     for(int32 Tier=0;Tier<3;++Tier)
      if(Layout.HitSkillControl(TouchPoint,Layout.SkillTier(Tier),Layout.SkillTierSize()))
      {
       if(MagicPage)PreviewAbility(SkillDetail,Tier);
       else SkillDrag.begin(int32(FingerIndex),SkillDetail,Tier,TouchPoint.X,TouchPoint.Y);
       return;
      }
    }
    const int32 RowCount=InDetail?1:SkillBook::rows(SkillPage);
    for(int32 Row=0;Row<RowCount;++Row)
    {
     const int32 Index=InDetail?SkillDetail:SkillBook::index(SkillPage,Row);
     if(Layout.HitSkillName(TouchPoint,Row,Trial,RowCount))
     {
      if(MagicPage)SkillDetail=Index;
      else SkillDrag.begin(int32(FingerIndex),Index,INDEX_NONE,TouchPoint.X,TouchPoint.Y);
      return;
     }
     if(Trial) continue;
     for(int32 Delta=-1;Delta<=1;Delta+=2)
      if(Layout.HitRank(TouchPoint,Row,Delta,RowCount))
      {
       if(Training.Change(Level,Index,Delta))
       {
        for(int32 Tier=0;Tier<3;++Tier)
         if(Training.Ranks[Index]==CryptSkills::Gates[Tier]-(Delta<0?1:0))
          AppendEvent(FString(Delta>0?TEXT("Unlocked ") : TEXT("Locked "))+UTF8_TO_TCHAR(CryptSkills::Tracks[Index].Tiers[Tier].Name));
       }
       return;
      }
    }
   }
   return;
  }
  if(Layout.HitGear(TouchPoint,Layout.SkillsTab())) { SkillPage=0; SkillDetail=INDEX_NONE; return; }
  if(Layout.HitGear(TouchPoint,Layout.SettingsTab())) { OpenPause(); return; }
  if(Layout.HitGear(TouchPoint,Layout.GearTab()))
  {
   bGearPage=!bGearPage;
   bSatchelJournal=false;
   return;
  }
  if(bGearPage && Layout.HitGear(TouchPoint,Layout.InSatchel(.19f,.79f)))
  {
   const bool bRemoving=EquippedWeapon==ECryptWeapon::Bow;
   EquipWeapon(bRemoving?ECryptWeapon::Unarmed:ECryptWeapon::Bow);
   InspectedItem=EquippedWeapon==ECryptWeapon::Bow?TEXT("Bow equipped."):bRemoving?TEXT("Bow unequipped; saved in backpack."):TEXT("Bow unavailable.");
   return;
  }
  if(bGearPage && Layout.HitGear(TouchPoint,Layout.InSatchel(.39f,.79f)))
  {
   ArrowType=(ArrowType+1)%3;
   return;
  }
  if(bGearPage && MerchantId==INDEX_NONE && Layout.HitGear(TouchPoint,Layout.InSatchel(.59f,.79f))) { ToggleTorch(); return; }
  if(bGearPage && MerchantId!=INDEX_NONE && Layout.HitGear(TouchPoint,Layout.InSatchel(.59f,.79f))) { BuyBomb(); return; }
  if(bGearPage && MerchantId!=INDEX_NONE && Layout.HitGear(TouchPoint,Layout.InSatchel(.79f,.79f)))
  {
   BuyArrows();
   return;
  }
  if(bGearPage && !Layout.HitPocket(TouchPoint,Layout.Save,Layout.UtilityRadius) &&
     !Layout.HitPocket(TouchPoint,Layout.Restore,Layout.UtilityRadius))
  {
   for(int32 Control=0;Control<4;++Control)
    if(Layout.HitGear(TouchPoint,Layout.GearButton(Control)))
    {
     if(Control==0 && !Relics.IsEmpty()) GearIndex=(GearIndex+Relics.Num()-1)%Relics.Num();
     if(Control==1 && !Relics.IsEmpty()) GearIndex=(GearIndex+1)%Relics.Num();
     if(Control==2) UseGear();
     if(Control==3 && MerchantId!=INDEX_NONE) SellGear();
     return;
    }
   if(MerchantId!=INDEX_NONE)
   {
    if(Layout.HitGear(TouchPoint,Layout.InSatchel(.59f,.51f))) StockIndex=(StockIndex+1)%8;
    if(Layout.HitGear(TouchPoint,Layout.InSatchel(.79f,.51f))) BuyGear();
   }
   return;
  }
  if(!bSatchelJournal && !bGearPage && (Layout.HitBomb(TouchPoint) || Layout.HitBomb(TouchPoint,true)))
  {
   if(BombCount<=0) InspectedItem=TEXT("No bombs in backpack.");
   else { ToggleInventory(); UseBomb(Layout.HitBomb(TouchPoint,true)); }
   return;
  }
  if(Layout.HitPocket(TouchPoint,Layout.Save,Layout.UtilityRadius))
  {
   InspectedItem.Reset();
   SaveProgress();
   return;
  }
  if(Layout.HitPocket(TouchPoint,Layout.Restore,Layout.UtilityRadius))
  {
   InspectedItem.Reset();
   RestoreProgress();
   return;
  }
  if(Layout.HitPocket(TouchPoint,Layout.SupplyPocket(0),Layout.ItemRadius))
  {
   bSatchelJournal=!bSatchelJournal;
   return;
  }
  if(bSatchelJournal)
  {
   bSatchelJournal=false;
   return;
  }
  const TCHAR* Weapons[]={TEXT("Unarmed"),TEXT("Longsword"),TEXT("Battle axe"),TEXT("Spear")};
  for(int32 Index=0;Index<4;++Index)
  {
   if(!Layout.HitPocket(TouchPoint,Layout.WeaponPocket(Index),Layout.ItemRadius)) continue;
   const auto Weapon=static_cast<ECryptWeapon>(Index);
   if(OwnsWeapon(Weapon))
   {
    EquipWeapon(Weapon);
    InspectedItem=Weapons[Index];
   }
   return;
  }
  const TCHAR* Supplies[]={TEXT("Field journal"),TEXT("Coin purse"),TEXT("Valley herbs"),TEXT("Lost crest"),TEXT("Pay chest")};
  const int32 Counts[]={1,1,GetPackedObjectiveCount(1),GetPackedObjectiveCount(2),GetPackedObjectiveCount(4)};
  for(int32 Index=1;Index<5;++Index)
   if(Counts[Index]>0 && Layout.HitPocket(TouchPoint,Layout.SupplyPocket(Index),Layout.ItemRadius))
    InspectedItem=Supplies[Index];
  return;
 }
 if(Layout.HitPocket(TouchPoint,Layout.LogOlder,13.f*Layout.Scale))
 {
  ScrollLog(1);
  return;
 }
 if(Layout.HitPocket(TouchPoint,Layout.LogNewer,13.f*Layout.Scale))
 {
  ScrollLog(-1);
  return;
 }
 if(Layout.Hit(TouchPoint,Layout.Interact) && !GetInteractionLabel().IsEmpty())
 {
  Interact();
  return;
 }
 if(Layout.Hit(TouchPoint,Layout.Jump)) JumpOrSwim();
 else if(Layout.Hit(TouchPoint,Layout.Attack))
 {
  if(EquippedWeapon==ECryptWeapon::Bow)
  {
   BowDragPoint=TouchPoint;
   BeginBowAim(int32(FingerIndex));
  }
  else if(EquippedWeapon==ECryptWeapon::Sword) BeginSwordInput(int32(FingerIndex));
  else Attack();
 }
}



float ACryptHero::GetAudioSetting(int32 Index) const
{
 const float Values[]={MasterVolume,MusicVolume,BattleVolume,FootstepVolume,EffectsVolume,SwimmingVolume};
 return Index>=0 && Index<6?Values[Index]:0.f;
}
void ACryptHero::SetAudioSetting(int32 Index,float Value)
{
 if(Index<0 || Index>=6) return;
 float* Values[]={&MasterVolume,&MusicVolume,&BattleVolume,&FootstepVolume,&EffectsVolume,&SwimmingVolume};
 const TCHAR* Keys[]={TEXT("MasterVolume"),TEXT("MusicVolume"),TEXT("BattleVolume"),TEXT("FootstepVolume"),TEXT("EffectsVolume"),TEXT("SwimmingVolume")};
 *Values[Index]=FMath::Clamp(Value,0.f,1.f);
 if(GConfig) { GConfig->SetFloat(TEXT("MindControl.Audio"),Keys[Index],*Values[Index],GGameUserSettingsIni); GConfig->Flush(false,GGameUserSettingsIni); }
}
void ACryptHero::TouchMoved(ETouchIndex::Type FingerIndex,FVector Location)
{
 PointerMoved(int32(FingerIndex),Location);
}

void ACryptHero::PointerMoved(int32 FingerIndex,FVector Location)
{
 if(Realm.IsOpen() && GEngine && GEngine->GameViewport)
 {
  FVector2D Size;
  GEngine->GameViewport->GetViewportSize(Size);
  if(Size.X>0. && Size.Y>0.)HandleRealm(Realm.Move(FingerIndex,Location.X,Size.X,Size.Y));
  return;
 }
 if(MenuOpen() || bLeaving)return;
 if(IsCoopGuest() && IsSailing() && Guns.move(int32(FingerIndex),Location.X,Location.Y))return;
 if(SkillDrag.finger==int32(FingerIndex))
 {
  SkillDrag.move(int32(FingerIndex),Location.X,Location.Y,SkillDragThreshold);
  return;
 }
 if(SpellDrag.move(int32(FingerIndex),Location.X,Location.Y))return;
 if(bInspectPlant && OrbitFinger==int32(FingerIndex))
 {
  const FVector2D At(Location.X,Location.Y);
  const FVector2D Motion=At-OrbitStart;
  PlantYaw=FMath::Fmod(PlantYaw+float(Motion.X)*OrbitRate,2.f*PI);
  PlantPitch=FMath::Clamp(PlantPitch+float(Motion.Y)*OrbitRate,-1.78f,1.28f);
  OrbitStart=At;
  return;
 }
 // Holding Attack occupies the aiming thumb. Drag that finger to steer the bow.
 if(!bBowAiming || BowAimFinger!=int32(FingerIndex) || !Controller || !GEngine || !GEngine->GameViewport)return;
 const FVector2D Now(Location.X,Location.Y);
 const FVector2D Drag=Now-BowDragPoint;
 BowDragPoint=Now;
 FVector2D Size;
 GEngine->GameViewport->GetViewportSize(Size);
 if(Size.X<=0. || Size.Y<=0.)return;
 const double DegreesPerPixel=100./FMath::Min(Size.X,Size.Y);
 FRotator Aim=GetControlRotation();
 Aim.Yaw=FRotator::NormalizeAxis(Aim.Yaw+Drag.X*DegreesPerPixel);
 Aim.Pitch=FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch)-Drag.Y*DegreesPerPixel,-65.,65.);
 Controller->SetControlRotation(Aim);
}

void ACryptHero::TouchReleased(ETouchIndex::Type FingerIndex,FVector Location)
{
 PointerReleased(int32(FingerIndex),Location);
}

void ACryptHero::PointerReleased(int32 FingerIndex,FVector Location)
{
 if(Realm.IsOpen())HandleRealm(Realm.Release(FingerIndex));
 if(MenuOpen() || bLeaving)return;
 if(IsCoopGuest() && IsSailing() && Guns.release(int32(FingerIndex),Location.X,Location.Y))return;
 if(MapGesture.release(int32(FingerIndex),FPlatformTime::Seconds())) return;
 if(SkillDrag.finger==int32(FingerIndex))
 {
  EndSkillDrag(int32(FingerIndex),FVector2D(Location.X,Location.Y));
  return;
 }
 if(SpellDrag.finger==int32(FingerIndex))
 {
  FVector2D ViewSize=FVector2D::ZeroVector;
  if(GEngine && GEngine->GameViewport)GEngine->GameViewport->GetViewportSize(ViewSize);
  EndSpellDrag(int32(FingerIndex),ViewSize.X,ViewSize.Y,FVector2D(Location.X,Location.Y));
  return;
 }
 if(OrbitFinger==int32(FingerIndex)){OrbitFinger=INDEX_NONE;return;}
 if(bSwordInputHeld && SwordInputFinger==int32(FingerIndex))
 {
  EndSwordInput(int32(FingerIndex));
  return;
 }
 if(IsSeated())return;
 if(bBowAiming && BowAimFinger==int32(FingerIndex))
 {
  EndBowAim(true);
  return;
 }
}

float ACryptHero::GetArmorRating() const
{
 return 4.f+CompletedDungeonCount(ClearedDungeons)*1.5f+(Level-1)*.55f+GearGrade(LootArmor)*1.25f+GetTraining().Value(CryptSkills::Id::Armor)+ClassBonus(HeroClasses::Trait::Armor);
}

float ACryptHero::GetDexterity() const
{
 return 18.f+CompletedDungeonCount(ClearedDungeons)*.8f+(Level-1)*.5f+(SwiftTime>0.f?10.f:0.f)+ClassBonus(HeroClasses::Trait::Dexterity);
}

FString ACryptHero::GetCombatTarget() const
{
 const int32 Dungeon=CryptDungeons::Current(GetActorLocation());
 const ACryptMonster* Target=nullptr;
 double Nearest=FMath::Square(780.);
 int32 Remaining=0;
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  if(It->GetRemainingHealth()<=0.f) continue;
  if(Dungeon!=INDEX_NONE && It->GetDungeon()==Dungeon) ++Remaining;
  const double Distance=FVector::DistSquared(GetActorLocation(),It->GetActorLocation());
  if(Distance<Nearest && CombatVisible(this,*It))
  {
   Target=*It;
   Nearest=Distance;
  }
 }
 FString Text;
 if(Dungeon!=INDEX_NONE)
  Text=FString::Printf(TEXT("%s | %d remaining"),CryptDungeons::Chambers[Dungeon].Name,Remaining);
 if(Target)
 {
  const auto& Profile=Target->Stats();
  const TCHAR* Weakness=Profile.Fire>1.2f || Profile.Storm>1.2f
   ? (Profile.Fire>Profile.Storm?TEXT(" | Weak: Fire"):TEXT(" | Weak: Storm")) : TEXT("");
  if(!Text.IsEmpty()) Text+=TEXT("\n");
  Text+=FString::Printf(TEXT("%s%s  %d/%d HP  |  Armor %d%s"),Target->IsBoss()?TEXT("Boss: "):TEXT(""),Profile.Name,
     FMath::CeilToInt(Target->GetRemainingHealth()),int32(Profile.Health),int32(Profile.Armor),Weakness);
 }
 return Text;
}

void ACryptHero::ReceiveCombatHit(float Rating,float Dexterity,ECryptDamage Element)
{
 if(bCoopProxy)
 {
  auto* OwnerHero=CoopOwner.Get();
  auto* Enemy=CombatEnemy.Get();
  if(OwnerHero && Enemy && Enemy->SaveId>=0 && !OwnerHero->IsCoopGuest())
  {
   CoopNet::Frame Hit;
   Hit.kind=CoopNet::Kind::Hurt;Hit.target=Enemy->SaveId;Hit.effect=uint8(Element);
   Hit.rating=Rating;Hit.dex=Dexterity;
   OwnerHero->SendCoop(Hit);
  }
  return;
 }
 if(CoopMenu.IsOpen())return;
 if(HurtCooldown>0.f || (Element==ECryptDamage::Poison && CleanTime>0.f)) return;
 using Skill=CryptSkills::Id;
 ACryptMonster* Source=CombatEnemy.Get();
 if(FMath::FRand()>CryptCombat::HitChance(Dexterity,GetDexterity()) ||
    (Bonus(Skill::Dodge)>0.f && FMath::FRand()<Bonus(Skill::Dodge)))
 {
  TriggerSkill(Skill::Dodge,Source);
  return;
 }
 HurtCooldown=.33f;
 const float Resist=Element==ECryptDamage::Fire?Bonus(Skill::FlameWard):Element==ECryptDamage::Storm?Bonus(Skill::StormWard):0.f;
 const bool Low=Health<50.f;
 const Skill Ward=Element==ECryptDamage::Fire?Skill::FlameWard:Element==ECryptDamage::Storm?Skill::StormWard:Skill::Armor;
 float Blocked=PendingBlock;
 PendingBlock=0.f;
 const auto Block=[&](const CryptSkills::Ability& A){ if(A.Kind==CryptSkills::Effect::Block) Blocked+=A.Amount; };
 CryptSkills::Trigger(GetTraining(),Ward,Block);
 if(Low) CryptSkills::Trigger(GetTraining(),Skill::Recovery,Block);
 const float Taken=FMath::Max(0.f,CryptCombat::Damage(Rating,GetArmorRating(),Element)*(1.f-Resist)-Blocked)*(WardTime>0.f?.6f:1.f);
 if(Taken>0.f && (bSpellBookOpen || bReagentShop))CloseBook();
 if(Taken>0.f)CloseGuild();
 if(Inn.busy() && Taken>0.f)
 {
  // Interrupt the visit without taking the key or reviving a defeated hero.
  if(Inn.inBed())SetLyingDown(false);
  Inn.cancel();
  EndInnVisit();
 }
 Health=FMath::Max(0.f,Health-Taken);
 RecoveryDelay=5.f;
 if(Taken>0.f)Buzz(FMath::GetMappedRangeValueClamped(FVector2f(2.f,40.f),FVector2f(.35f,1.f),Taken));
 AppendEvent(FString::Printf(TEXT("You take %d damage."),FMath::CeilToInt(Taken)));
 if(Health>0.f)
 {
  TriggerSkill(Ward,Source);
  if(Low) TriggerSkill(Skill::Recovery,Source);
  return;
 }
 StableHorse();
 EndBowAim(false);
 LeaveStern();
 if(IsSailing() && !bGuestSession)ReturnVessel();
 const int32 Dungeon=CryptDungeons::Current(GetActorLocation());
 FVector Safe=FindInnBedroom(this);
 if(Dungeon!=INDEX_NONE) Safe=CryptDungeons::SurfaceArrival(Dungeon);
 SetActorLocation(Safe,false,nullptr,ETeleportType::TeleportPhysics);
 TravelView.reset();
 GetCharacterMovement()->StopMovementImmediately();
 Health=100.f;
 Stamina=100.f;
 Mana=75.f;
 StrikeDuration=0.f;
 ResetSkillStrike();
 PendingBlock=0.f;
 SkillDrag.cancel();
 SwordComboStep=0; QueuedSwordModes.Reset();
 AttackCooldown=0.f;
 SpellCooldown=0.f;
 OceanActionTime=0.f;
 StrikeTrail.Reset();
 HurtCooldown=2.f;
 Dialogue=TEXT("You were defeated and retreated to safety.");
 AppendEvent(Dialogue);
 DialogueTime=4.f;
}

void ACryptHero::CheckDungeonClear(int32 Dungeon)
{
 if(Dungeon<0 || Dungeon>=CryptDungeons::Count || (ClearedDungeons & (1u<<Dungeon))) return;
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
  if(It->GetDungeon()==Dungeon && It->GetRemainingHealth()>0.f) return;
 ClearedDungeons|=1u<<Dungeon;
 AddExperience(220);
 AddTreasure(10+Dungeon*2);
 Health=100.f;
 Stamina=100.f;
 Mana=75.f;
 Dialogue=FString::Printf(TEXT("%s cleared. Armor and dexterity increased."),CryptDungeons::Chambers[Dungeon].Name);
 AppendEvent(Dialogue);
 DialogueTime=6.f;
}

void ACryptHero::ShowSpell(FVector From,FVector To,ECryptDamage Element,FLinearColor Color)
{
 if(Element==ECryptDamage::Fire)
 {
  SpawnFlame(From,To,28.,.50f);
  SpawnFlame(To,To+FVector(0,0,36),24.,.68f,true,.50f);
  return;
 }
 auto* EffectMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 const auto Part=[&](FVector Position,FVector Scale,FRotator Rotation,float Duration)
 {
  auto* Effect=GetWorld()->SpawnActor<AStaticMeshActor>(Position,Rotation);
  if(!Effect) return;
  auto* Shape=Effect->GetStaticMeshComponent();
  Shape->SetMobility(EComponentMobility::Movable);
  Shape->SetStaticMesh(EffectMesh);
  Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Shape->SetCastShadow(false);
  if(Base)
  {
   auto* Tint=UMaterialInstanceDynamic::Create(Base,Effect);
   Tint->SetVectorParameterValue(TEXT("Color"),Color);
   Shape->SetMaterial(0,Tint);
  }
  Effect->SetActorScale3D(Scale);
  Effect->SetLifeSpan(Duration);
 };
 const FVector Side=FVector::CrossProduct((To-From).GetSafeNormal(),FVector::UpVector);
 FVector Start=From;
 for(int32 N=1;N<=6;++N)
 {
  const FVector End=FMath::Lerp(From,To,N/6.)+Side*(N==6?0:(N%2?-21:21));
  const FVector Segment=End-Start;
  Part((Start+End)*.5,FVector(Segment.Size()/100.,.08,.08),Segment.Rotation(),.23f);
  Start=End;
 }
}

float ACryptHero::ManaCost(int32 Index) const
{
 return SkillBook::mana(GetTraining(),Index)*(1.f+ClassBonus(HeroClasses::Trait::ManaCost));
}

FString ACryptHero::CastIssue(int32 Index) const
{
 if(IsRiding())return TEXT("Dismount before casting.");
 if(!Spellcraft::known(Index))return TEXT("Unknown spell.");
 const auto& Art=Spellcraft::Spells[Index];
 if(Level<Art.level)return FString::Printf(TEXT("Reach level %d to learn this spell."),Art.level);
 const int32 Missing=Ingredients.missing(Index);
 if(Missing!=INDEX_NONE)
  return FString::Printf(TEXT("Missing %s. Track it under Plants."),UTF8_TO_TCHAR(Spellcraft::Plants[Missing].name));
 if(Mana<ManaCost(Index))return TEXT("Not enough mana.");
 if(SpellCooldown>0.f || AttackCooldown>0.f || StrikeDuration>0.f)return TEXT("Recovering...");
 if(Index==Spellcraft::Mend && Health>=100.f)return TEXT("Health is full.");
 if(Index==Spellcraft::Refresh && Stamina>=100.f)return TEXT("Stamina is full.");
 return {};
}

void ACryptHero::CastSpell(ECryptDamage Element)
{
 if(MenuOpen() || bLeaving)return;
 if(bInventoryOpen)return;
 CastFormula(Element==ECryptDamage::Fire?Spellcraft::Ember:Spellcraft::Storm);
}

void ACryptHero::CastFormula(int32 Index)
{
 if(IsClimbingStern() || IsSeated() || bBowAiming || (bInventoryOpen && !bSpellBookOpen))return;
 const auto Fail=[&](const FString& Message)
 {
  // Transient shortages (mana and cooldown) are recomputed each draw.
  if(!bSpellBookOpen){Dialogue=Message;DialogueTime=2.f;}
 };
 const FString Issue=CastIssue(Index);
 if(!Issue.IsEmpty()){Fail(Issue);return;}
 using Skill=CryptSkills::Id;
 const bool bFire=SkillBook::applies(Skill::Fire,Index);
 const bool bArea=Index==Spellcraft::Tempest;
 const FVector Start=GetActorLocation()+FVector(0,0,30);
 ACryptMonster* Target=nullptr;
 AActor* Resident=nullptr;
 FVector ResidentPoint=Start;
 TArray<ACryptMonster*,TInlineAllocator<8>> Others;
 double Nearest=FMath::Square(SkillBook::range(GetTraining(),Index));
 if(Spellcraft::targeted(Index))
 {
  for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
  {
   if(It->GetRemainingHealth()<=0.f)continue;
   const FVector Offset=It->GetActorLocation()-Start;
   const double Range=Offset.SizeSquared();
   if(Range>=Nearest || (!bArea && FVector::DotProduct(Offset.GetSafeNormal(),GetActorForwardVector())<=.39) ||
      !CombatVisible(this,*It))continue;
   if(bArea && Target)Others.Add(*It);
   else
   {
    Target=*It;
    if(!bArea)Nearest=Range;
   }
  }
  // Require a deliberate line of aim before allowing a resident-only cast.
  // Check first so a miss does not spend mana or ingredients.
  if(!Target && !bGuestSession && !bLeaving)
   Resident=TownCombat::ArrowTarget(this,Start,Start+GetActorForwardVector()*SkillBook::range(GetTraining(),Index),ResidentPoint);
  if(!Target && !Resident)
  {
   const FString Reason=bArea?TEXT("No visible foes nearby."):TEXT("Face an enemy within spell range.");
   if(bSpellBookOpen)SpellFeedback=Reason;
   else Fail(Reason);
   return;
  }
 }

 // Book, quick slots and the Cast Spell button all commit here, after all
 // checks including line of sight. Target failures never take ingredients.
 if(!Ingredients.spend(Index,Level,ManaCost(Index),Mana))return;
 if(bSpellBookOpen)CloseBook();
 SpellCooldown=SkillBook::baseCooldown(GetTraining())*(1.f+ClassBonus(HeroClasses::Trait::Cooldown));
 AttackCooldown=.42f;
 // Keep casting in place. The high-circle jump is a pelvis/feet motion
 // inside the baked clip, never an impulse on the player collision capsule.
 const double GroundSpeed=GetVelocity().Size2D();
 const bool Grounded=GetCharacterMovement()->IsMovingOnGround();
 UAnimSequence* Motion=(Target || Resident)?OceanCast:OceanCastAura;
 if(Grounded && GroundSpeed>195. && OceanRunCast)Motion=OceanRunCast;
 else if(Grounded && GroundSpeed>15. && OceanWalkCast)Motion=OceanWalkCast;
 else if(Grounded && (Index==Spellcraft::Restore || bArea) && OceanCastLeap)Motion=OceanCastLeap;
 PlayOceanAction(Motion?Motion:OceanAttack,Motion?.90f:.42f);
 Dialogue=FString::Printf(TEXT("Cast %s"),UTF8_TO_TCHAR(Spellcraft::Spells[Index].name));
 DialogueTime=1.6f;
 if(!Target && !Resident)
 {
  switch(Index)
  {
   case Spellcraft::Mend: Health=FMath::Min(100.f,Health+30.f);break;
   case Spellcraft::Refresh: Stamina=FMath::Min(100.f,Stamina+60.f);break;
   case Spellcraft::Ward: WardTime=45.f;break;
   case Spellcraft::Purify: Health=FMath::Min(100.f,Health+55.f);CleanTime=FMath::Max(45.f,CleanTime);break;
   case Spellcraft::Haste: SwiftTime=60.f;GetCharacterMovement()->MaxWalkSpeed=728.f;break;
   case Spellcraft::Veil: VeilTime=15.f;break;
   case Spellcraft::Restore: Health=Stamina=100.f;CleanTime=90.f;break;
   default: break;
  }
  SpellCastVisual::Play(this,Index,{});
  TriggerSkill(Skill::Focus,nullptr);
  TriggerSkill(Skill::Haste,nullptr);
  return;
 }
 StopSneaking();
 VeilTime=0.f;
 const bool bDark=Index==Spellcraft::Venom || Index==Spellcraft::Drain;
 const ECryptDamage Element=bFire?ECryptDamage::Fire:bDark?ECryptDamage::Poison:ECryptDamage::Storm;
 if(Resident)
 {
  // Residents do not own the monster status timer. Resolve Venom's
  // eight five-point poison ticks as a single damage event.
  const float Power=Index==Spellcraft::Venom?40.f:SkillBook::power(GetTraining(),Index);
  if(bArea)
   TownCombat::Strike(this,Start,GetActorForwardVector(),SkillBook::range(GetTraining(),Index),-1.,Power,Element,true);
  else
  {
   const float Before=TownCombat::Health(Resident);
   if(TownCombat::Hurt(this,Resident,Power,Element) && Index==Spellcraft::Drain)
   {
    const float Dealt=FMath::Max(0.f,Before-TownCombat::Health(Resident));
    Health=FMath::Min(100.f,Health+.5f*Dealt);
   }
  }
  SpellCastVisual::Play(this,Index,{ResidentPoint});
  TriggerSkill(Skill::Focus,nullptr);
  TriggerSkill(Skill::Haste,nullptr);
  return;
 }
 const FVector Hit=Target->GetActorLocation()+FVector(0,0,22);
 TArray<FVector> Impacts{Hit};
 const float SpellBefore=Target->GetRemainingHealth();
 if(Index==Spellcraft::Venom)
 {
  Target->ApplyArrowEffect(false,8);
  Target->ExposeArmor(8.f);
  NoticeEnemy(Target);
 }
 else if(Index==Spellcraft::Drain)
 {
  Target->TakeHit(SkillBook::power(GetTraining(),Index),GetDexterity(),Element);
  Health=FMath::Min(100.f,Health+.5f*(SpellBefore-Target->GetRemainingHealth()));
 }
 else
 {
  const float Power=SkillBook::power(GetTraining(),Index);
  if(bArea)
  {
   Target->Pin(5.f);
   for(auto* Other:Others)
   {
    const auto End=Other->GetActorLocation();
    if(Impacts.Num()<8)Impacts.Add(End+FVector(0,0,22));
    else ShowSpell(End+FVector(0,0,285),End,Element,FLinearColor(.35f,.72f,1.f));
    Other->Pin(5.f);
    Other->TakeHit(Power,GetDexterity(),Element);
   }
  }
  Target->TakeHit(Power,GetDexterity(),Element);
  TriggerSkill(bFire?Skill::Fire:Skill::Storm,Target,SpellBefore-Target->GetRemainingHealth());
 }
 if(FVector::DistSquared(Start,Hit)>600.*600.) TriggerSkill(Skill::Reach,Target,SpellBefore-Target->GetRemainingHealth());
 TriggerSkill(Skill::Focus,Target);
 TriggerSkill(Skill::Haste,Target);
 if(!SkillBook::applies(Skill::Chain,Index)){SpellCastVisual::Play(this,Index,Impacts);return;}
 ACryptMonster* Chain=nullptr;
 Nearest=FMath::Square(430.);
 for(TActorIterator<ACryptMonster> It(GetWorld());It;++It)
 {
  if(*It==Target || It->GetRemainingHealth()<=0.f) continue;
  const double Range=FVector::DistSquared(It->GetActorLocation(),Hit);
  if(Range<Nearest && CombatVisible(Target,*It))
  {
   Chain=*It;
   Nearest=Range;
  }
 }
 if(Chain)
 {
  Impacts.Add(Chain->GetActorLocation()+FVector(0,0,22));
  Chain->TakeHit(SkillBook::chainPower(GetTraining()),GetDexterity(),Element);
  TriggerSkill(Skill::Chain,Chain,0.f,Target);
 }
 SpellCastVisual::Play(this,Index,Impacts);
}

namespace
{
 constexpr int32 RelicShapes=16;
 constexpr int32 RelicFinishes=16;
 constexpr int32 RelicGrades=16;
 constexpr int32 RelicCount=RelicShapes*RelicFinishes*RelicGrades;
 const TCHAR* RelicNames[]={
  TEXT("Knife"),TEXT("Shortsword"),TEXT("Longsword"),TEXT("Ritual blade"),
  TEXT("Shield"),TEXT("Armguard"),TEXT("Chestguard"),TEXT("Ward plate"),
  TEXT("Flask"),TEXT("Tonic"),TEXT("Elixir"),TEXT("Draught"),
  TEXT("Shard"),TEXT("Crystal"),TEXT("Geode"),TEXT("Crownstone")
 };
 const TCHAR* FinishNames[]={
  TEXT("Iron"),TEXT("Silver"),TEXT("Bronze"),TEXT("Gold"),TEXT("Jade"),TEXT("Ruby"),
  TEXT("Sapphire"),TEXT("Amethyst"),TEXT("Onyx"),TEXT("Pearl"),TEXT("Copper"),TEXT("Amber"),
  TEXT("Quartz"),TEXT("Obsidian"),TEXT("Moonstone"),TEXT("Verdigris")
 };

 FString RelicName(int32 Id)
 {
  if(Id<0 || Id>=RelicCount) return FString();
  return FString::Printf(TEXT("%s %s +%d"),FinishNames[(Id/RelicShapes)%RelicFinishes],
     RelicNames[Id%RelicShapes],1+Id/(RelicShapes*RelicFinishes));
 }
}

void ACryptHero::AppendEvent(const FString& Message)
{
 if(Message.IsEmpty()) return;
 EventLog.Add(Message);
 if(EventLog.Num()>120) EventLog.RemoveAt(0);
 if(LogOffset>0) ScrollLog(1);
}

void ACryptHero::ScrollLog(int32 Delta)
{
 LogOffset=FMath::Clamp(LogOffset+Delta,0,FMath::Max(0,EventLog.Num()-3));
}

void ACryptHero::UpdateChart()
{
 const int32 Here=CryptDungeons::ChartDungeon(GetActorLocation());
 if(Here!=ChartIndex)
 {
  MapGesture.changeLevel(Here!=INDEX_NONE,FPlatformTime::Seconds());
  if(Here!=INDEX_NONE) AppendEvent(FString::Printf(TEXT("Entered %s."),CryptDungeons::Chambers[Here].Name));
  else if(ChartIndex!=INDEX_NONE) AppendEvent(TEXT("Returned to the surface."));
  ChartIndex=Here;
 }
 if(Here!=INDEX_NONE)
 {
  const int32 Tile=CryptDungeons::ChartTile(Here,GetActorLocation());
  if(Tile!=INDEX_NONE)
   ChartTiles.Add(Here*CryptDungeons::ChartColumns*CryptDungeons::ChartRows+Tile);
 }
}

AActor* ACryptHero::FindSecret(const FVector* Blast) const
{
 const FVector Here=Blast?*Blast:GetActorLocation();
 if(!Blast && ChartIndex==INDEX_NONE && (bCastlePassageOpen || CryptWorld::CastleRadius(Here.X,Here.Y)>810.))return nullptr;
 const auto* Mode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
 if(!Mode)return nullptr;
 const double Feet=Here.Z-(Blast?15.:GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
 AActor* Closest=nullptr;
 double Distance=FMath::Square(600.);
 for(const auto& WeakSeal:Mode->PassageSeals)
 {
  AActor* Seal=WeakSeal.Get();
  if(!Seal || Seal->IsHidden())continue;
  const bool bFloor=Seal->ActorHasTag(TEXT("CastleHiddenFloor"));
  if(!bFloor && Seal->Tags.Num()<2)continue;
  const FVector Center=Seal->GetActorLocation();
  const double Threshold=bFloor?Center.Z+10.:Center.Z-PassagePlan::Height*.5;
  if(!PassagePlan::InReach(bFloor,Here.X-Center.X,Here.Y-Center.Y,Feet-Threshold))continue;
  const double Candidate=FVector::DistSquared(Here,Center);
  if(Candidate<Distance)
  {
   FCollisionQueryParams Ray;
   Ray.AddIgnoredActor(this);
   Ray.AddIgnoredActor(Seal);
   if(GetWorld()->LineTraceTestByChannel(Here,Center,ECC_Visibility,Ray))continue;
   Closest=Seal;
   Distance=Candidate;
  }
 }
 return Closest;
}

void ACryptHero::NoticeEnemy(ACryptMonster* Enemy)
{
 CombatEnemy=Enemy;
 CombatEnemyTime=GetWorld()->GetTimeSeconds();
}

const ACryptMonster* ACryptHero::GetCombatEnemy() const
{
 const auto* Enemy=CombatEnemy.Get();
 return Enemy && Enemy->CanBeTargeted() && GetWorld()->GetTimeSeconds()-CombatEnemyTime<8.f
  ? Enemy : nullptr;
}

void ACryptHero::ReportEnemyHit(ACryptMonster* Enemy,float Damage)
{
 NoticeEnemy(Enemy);
 if(Enemy->GetRemainingHealth()>0.f)
 {
  AppendEvent(FString::Printf(TEXT("Hit %s for %d."),Enemy->Stats().Name,FMath::CeilToInt(Damage)));
  return;
 }
 TriggerSkill(CryptSkills::Id::Siphon,Enemy);
 Health=FMath::Min(100.f,Health+GetTraining().Value(CryptSkills::Id::Siphon));
 AddExperience(Enemy->IsBoss()?150:35);
 const int32 Item=FMath::RandRange(0,RelicCount-1);
 Relics.Add(Item);
 AppendEvent(FString::Printf(TEXT("%s defeated. Looted %s."),Enemy->Stats().Name,*RelicName(Item)));
 const int32 Shape=Item%RelicShapes;
 const FString Path=FString::Printf(TEXT("/Game/Characters/Town/DungeonAssets/Loot%02d.Loot%02d"),Shape,Shape);
 auto* RelicMesh=LoadObject<UStaticMesh>(nullptr,*Path);
 if(!RelicMesh) return;
 const FVector At=Enemy->GetActorLocation()+FVector(0,0,8);
 if(auto* Display=GetWorld()->SpawnActor<AStaticMeshActor>(At,FRotator(0,Item%360,0)))
 {
  auto* Visual=Display->GetStaticMeshComponent();
  Visual->SetMobility(EComponentMobility::Movable);
  Visual->SetStaticMesh(RelicMesh);
  Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  const int32 Finish=(Item/RelicShapes)%RelicFinishes;
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  if(Base)
  {
   auto* Tint=UMaterialInstanceDynamic::Create(Base,Display);
   Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor::MakeFromHSV8(uint8(Finish*16),170,215));
   Visual->SetMaterial(0,Tint);
  }
  Display->SetActorScale3D(FVector(1.f+.025f*(Item/(RelicShapes*RelicFinishes))));
  Display->SetLifeSpan(3.f);
 }
}

FString ACryptHero::GetRelicSummary() const
{
 return Relics.IsEmpty()?FString(TEXT("No relics collected")):
  FString::Printf(TEXT("Relics %d  |  %s"),Relics.Num(),*RelicName(Relics.Last()));
}

int32 ACryptHero::FindMerchant(bool* Reagents) const
{
 if(Reagents) *Reagents=false;
 if(ChartIndex!=INDEX_NONE) return INDEX_NONE;
 double Nearest=FMath::Square(290.);
 int32 Shop=INDEX_NONE;
 const auto Consider=[&](const AActor* Seller)
 {
  if(!Seller->ActorHasTag(TEXT("TownMerchant")) || Seller->Tags.Num()<2 || TownCombat::Down(Seller)) return;
  const FVector P=Seller->GetActorLocation();
  if(FMath::Abs(P.Z-GetActorLocation().Z)>215.) return;
  const double Distance=FVector::DistSquared2D(GetActorLocation(),P);
  if(Distance<Nearest)
  {
   Nearest=Distance;
   Shop=FCString::Atoi(*Seller->Tags[1].ToString());
   if(Reagents) *Reagents=Seller->ActorHasTag(TEXT("ReagentSeller"));
  }
 };
 if(Frontier::InMarket(GetActorLocation().X,GetActorLocation().Y) ||
    FVector::DistSquared2D(GetActorLocation(),FVector(CryptWorld::RavenMarketX,0,0))<FMath::Square(1900.) ||
    FVector::DistSquared2D(GetActorLocation(),FVector(RavenPlan::Shops[2].x,RavenPlan::Shops[2].y,0))<FMath::Square(1600.))
 {
  for(TActorIterator<ASkeletalMeshActor> It(GetWorld());It;++It) Consider(*It);
 }
 else for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It) Consider(*It);
 return Shop;
}

int32 ACryptHero::StockItem() const
{
 if(MerchantId==INDEX_NONE) return INDEX_NONE;
 const int32 Pitch[]={0,2,4,7,8,9,10,11};
 const int32 Shape=Pitch[StockIndex];
 return Shape+((MerchantId+StockIndex*3)%16)*16+((MerchantId/6+StockIndex/4)%4)*256;
}

FString ACryptHero::GetGearSelection() const
{
 if(!Relics.IsValidIndex(GearIndex)) return TEXT("No loot in the bag");
 const int32 Item=Relics[GearIndex];
 const int32 Shape=Item%16;
 FString Info;
 if(Shape<4) Info=FString::Printf(TEXT("Weapon bonus %d"),FMath::RoundToInt(GearGrade(Item)*1.4f));
 else if(Shape<8) Info=FString::Printf(TEXT("Armor bonus %d"),FMath::RoundToInt(GearGrade(Item)*1.25f));
 else if(Shape<12) Info=FString::Printf(TEXT("Restore health and mana"));
 else Info=TEXT("Collectible");
 if(Item==LootWeapon || Item==LootArmor) Info+=TEXT(" (equipped)");
 return FString::Printf(TEXT("%d / %d   %s\n%s"),GearIndex+1,Relics.Num(),*RelicName(Item),*Info);
}

FString ACryptHero::GetMerchantStock() const
{
 const int32 Item=StockItem();
 return Item==INDEX_NONE ? FString() : FString::Printf(TEXT("%s   |   %d treasure"),*RelicName(Item),3+GearGrade(Item)*2);
}

FString ACryptHero::GetEquippedGear() const
{
 const FString Weapon=LootWeapon==INDEX_NONE?FString(TEXT("Base weapon")):RelicName(LootWeapon);
 const FString Armor=LootArmor==INDEX_NONE?FString(TEXT("Base armor")):RelicName(LootArmor);
 return FString::Printf(TEXT("%s  /  %s"),*Weapon,*Armor);
}

FString ACryptHero::GetGearAction() const
{
 if(!Relics.IsValidIndex(GearIndex)) return TEXT("Use");
 const int32 Shape=Relics[GearIndex]%16;
 if(Shape<8) return (Relics[GearIndex]==LootWeapon || Relics[GearIndex]==LootArmor)?TEXT("Unequip"):TEXT("Equip");
 if(Shape<12) return TEXT("Drink");
 return TEXT("Inspect");
}

void ACryptHero::UseGear()
{
 if(!Relics.IsValidIndex(GearIndex)) return;
 const int32 Item=Relics[GearIndex];
 const int32 Shape=Item%16;
 const FString Label=RelicName(Item);
 if(Shape<4)
 {
  if(StrikeDuration>0.f) return;
  if(LootWeapon==Item)
  {
   EquipWeapon(ECryptWeapon::Unarmed);
   InspectedItem=TEXT("Weapon unequipped.");
   return;
  }
  const ECryptWeapon Family=Shape==3?ECryptWeapon::Spear:ECryptWeapon::Sword;
  ActiveWeaponMask|=1<<int32(Family);
  EquipWeapon(Family);
  LootWeapon=Item;
  InspectedItem=FString::Printf(TEXT("Equipped %s."),*Label);
 }
 else if(Shape<8)
 {
  if(LootArmor==Item)
  {
   LootArmor=INDEX_NONE;
   InspectedItem=TEXT("Armor unequipped.");
   return;
  }
  LootArmor=Item;
  InspectedItem=FString::Printf(TEXT("Equipped %s."),*Label);
 }
 else if(Shape<12)
 {
  if(Health>=100.f && Mana>=75.f)
  {
   InspectedItem=TEXT("Health and mana are full.");
   return;
  }
  Health=FMath::Min(100.f,Health+18.f+GearGrade(Item)*4.f);
  Mana=FMath::Min(75.f,Mana+6.f+GearGrade(Item)*2.f);
  Relics.RemoveAt(GearIndex);
  GearIndex=FMath::Clamp(GearIndex,0,FMath::Max(0,Relics.Num()-1));
  InspectedItem=FString::Printf(TEXT("Drank %s."),*Label);
 }
 else
 {
  InspectedItem=Label;
  return;
 }
 AppendEvent(InspectedItem);
}

void ACryptHero::BuyGear()
{
 const int32 Item=StockItem();
 if(Item==INDEX_NONE || FindMerchant()!=MerchantId) return;
 const int32 Price=3+GearGrade(Item)*2;
 if(TreasureCount<Price)
 {
  InspectedItem=TEXT("Not enough treasure.");
  return;
 }
 TreasureCount-=Price;
 Relics.Add(Item);
 GearIndex=Relics.Num()-1;
 InspectedItem=FString::Printf(TEXT("Bought %s."),*RelicName(Item));
 AppendEvent(InspectedItem);
}

void ACryptHero::SellGear()
{
 if(MerchantId==INDEX_NONE || FindMerchant()!=MerchantId || !Relics.IsValidIndex(GearIndex)) return;
 const int32 Item=Relics[GearIndex];
 if(Item==LootWeapon || Item==LootArmor)
 {
  InspectedItem=TEXT("Unequip this item before selling.");
  return;
 }
 const int32 Price=1+GearGrade(Item);
 TreasureCount+=Price;
 Relics.RemoveAt(GearIndex);
 GearIndex=FMath::Clamp(GearIndex,0,FMath::Max(0,Relics.Num()-1));
 InspectedItem=FString::Printf(TEXT("Sold %s for %d."),*RelicName(Item),Price);
 AppendEvent(InspectedItem);
}

void ACryptHero::AddExperience(int32 Points)
{
 const int32 Previous=Level;
 CryptSkills::Award(Level,Experience,Points);
 if(Level>Previous)
 {
  AppendEvent(FString::Printf(TEXT("Level %d  +%d skill points  |  Bag > Skills"),
   Level,(Level-Previous)*CryptSkills::PerLevel));
  for(const auto& Art:Spellcraft::Spells)
   if(Previous<Art.level && Art.level<=Level)
    AppendEvent(FString::Printf(TEXT("New spell: %s"),UTF8_TO_TCHAR(Art.name)));
 }
}

FString ACryptHero::GetArrowLabel() const
{
 const TCHAR* Names[]={TEXT("Standard"),TEXT("Poison"),TEXT("Fire")};
 return FString::Printf(TEXT("%s: %d"),Names[ArrowType],Arrows[ArrowType]);
}

void ACryptHero::BuyArrows()
{
 constexpr int32 Bundle=12;
 const int32 Price=ArrowType==0?4:9;
 if(MerchantId==INDEX_NONE || FindMerchant()!=MerchantId) return;
 if(TreasureCount<Price || Arrows[ArrowType]>999-Bundle)
 {
  InspectedItem=TreasureCount<Price?TEXT("Not enough treasure."):TEXT("Quiver is full.");
  return;
 }
 TreasureCount-=Price;
 Arrows[ArrowType]+=Bundle;
 InspectedItem=FString::Printf(TEXT("Bought %d arrows. %s"),Bundle,*GetArrowLabel());
 AppendEvent(InspectedItem);
}

void ACryptHero::BuildSwordBlade()
{
 if(!SwordBlade) return;
 // Actual diamond-section blade with a taper and pointed tip, in centimeters.
 // Origin is the center of the grip, +Z is the long axis.
 const FVector V[]={{-3.4,0,10},{0,-.65,10},{3.4,0,10},{0,.65,10},
                    {-2.4,0,74},{0,-.40,74},{2.4,0,74},{0,.40,74},{0,0,88}};
 TArray<FVector> Vertices,Normals;
 TArray<int32> Triangles;
 TArray<FVector2D> UVs;
 TArray<FLinearColor> Colors;
 TArray<FProcMeshTangent> Tangents;
 const auto Face=[&](int32 A,int32 B,int32 C)
 {
  const FVector Normal=FVector::CrossProduct(V[B]-V[A],V[C]-V[A]).GetSafeNormal();
  const int32 Base=Vertices.Num();
  for(int32 Index : {A,B,C})
  {
   Vertices.Add(V[Index]); Normals.Add(Normal);
   UVs.Add(FVector2D(V[Index].X/8.+.5,V[Index].Z/88.));
   Colors.Add(FLinearColor::White);
  }
  Triangles.Append({Base,Base+1,Base+2,Base,Base+2,Base+1});
 };
 for(int32 I=0;I<4;++I)
 {
  const int32 J=(I+1)%4;
  Face(I,J,4+J); Face(I,4+J,4+I); Face(4+I,4+J,8);
 }
 Face(0,2,1); Face(0,3,2);
 SwordBlade->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,UVs,Colors,Tangents,false);
 SwordBlade->SetAbsolute(false,false,true);
 const FTransform Hand=GripBone.IsNone()?GetRootComponent()->GetComponentTransform():GetMesh()->GetSocketTransform(GripBone);
 if(!GripBone.IsNone())
  SwordBlade->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,GripBone);
 // Calibrate once from the neutral hand; never overwrite the animated wrist
 // orientation in actor Tick. Local transform follows every evaluated pose.
 const FVector Forward=GetActorForwardVector(), Right=GetActorRightVector();
 const FVector Direction=(Forward*.94+Right*.12-FVector::UpVector*.28).GetSafeNormal();
 const FQuat GripRotation=FRotationMatrix::MakeFromZX(Direction,Right).ToQuat();
 FVector Palm=Hand.GetLocation();
 if(!GripBone.IsNone())
 {
  FVector AlongPalm=-FVector::UpVector;
  for(const FName Forearm : {FName(TEXT("forearm_R")),FName(TEXT("lowerarm_r")),FName(TEXT("RightForeArm")),FName(TEXT("mixamorig:RightForeArm"))})
  {
   if(!GetMesh()->DoesSocketExist(Forearm)) continue;
   const FVector Axis=(Palm-GetMesh()->GetSocketLocation(Forearm)).GetSafeNormal();
   if(!Axis.IsNearlyZero()) AlongPalm=Axis;
   break;
  }
  Palm+=AlongPalm*5.f;
 }
 else
 {
  Palm=GetActorLocation()+Right*30.f+Forward*16.f-FVector::UpVector*8.f;
  UE_LOG(LogTemp,Error,TEXT("Sword: right hand bone missing, using visible root fallback"));
 }
 SwordBlade->SetRelativeLocationAndRotation(Hand.InverseTransformPosition(Palm),Hand.GetRotation().Inverse()*GripRotation);
 SwordBlade->SetWorldScale3D(FVector::OneVector);
 SwordBlade->SetBoundsScale(2.f);
 if(auto* Steel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_HeroSwordSteel.M_HeroSwordSteel")))
  SwordBlade->SetMaterial(0,Steel);
}
bool ACryptHero::IsCastingMotion() const
{
 return OceanActionTime>0.f && ActiveOceanAnimation &&
   (ActiveOceanAnimation==OceanCast || ActiveOceanAnimation==OceanCastAura ||
    ActiveOceanAnimation==OceanCastLeap || ActiveOceanAnimation==OceanWalkCast ||
    ActiveOceanAnimation==OceanRunCast);
}

void ACryptHero::UpdateSwordVisual()
{
 if(!SwordBlade || !WeaponHead || !WeaponGrip) return;
 const bool bShow=VisibleWeapon()==ECryptWeapon::Sword && ChopTime<=0.f;
 SwordBlade->SetVisibility(bShow);
 if(!bShow) return;
 for(UStaticMeshComponent* Part : {SwordVisual,WeaponHead,WeaponGrip})
 {
  Part->SetVisibility(true);
 }
}
void ACryptHero::ToggleTorch()
{
 bTorchEquipped=!bTorchEquipped;
 InspectedItem=bTorchEquipped?TEXT("Torch equipped."):TEXT("Torch stored.");
 UpdateTorch();
}
void ACryptHero::UpdateTorch()
{
 const bool bLit=bTorchEquipped && !IsRiding() && !IsClimbingStern() && MotionSkill==INDEX_NONE && !bSwimmingPool && !bBowAiming && !IsSeated() && !IsCastingMotion();
 if(!bLit)
 {
  if(TorchLight) TorchLight->SetVisibility(false);
  if(TorchVisual) TorchVisual->SetVisibility(false);
  return;
 }
 FVector Grip=GetActorLocation()+GetActorForwardVector()*35.-GetActorRightVector()*30.+FVector(0,0,35);
 for(const FName Socket:{FName(TEXT("hand_L")),FName(TEXT("LeftHand")),FName(TEXT("mixamorig:LeftHand")),FName(TEXT("hand_l"))})
  if(GetMesh()->DoesSocketExist(Socket)) { Grip=GetMesh()->GetSocketLocation(Socket); break; }
 if(!TorchLight)
 {
  TorchLight=NewObject<UPointLightComponent>(this);
  AddInstanceComponent(TorchLight);
  TorchLight->SetupAttachment(GetRootComponent());
  TorchLight->SetMobility(EComponentMobility::Movable);
  TorchLight->SetLightColor(FLinearColor(1.f,.52f,.18f));
  TorchLight->SetAttenuationRadius(900.f);
  TorchLight->SetCastShadows(false);
  TorchLight->RegisterComponent();
  // No placeholder: the visible torch requires the native Hunyuan3D asset.
  if(auto* Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Environment/GildedCrown/Runtime/Torch/Torch.Torch")))
  {
   TorchVisual=NewObject<UStaticMeshComponent>(this);
   AddInstanceComponent(TorchVisual);
   TorchVisual->SetupAttachment(GetRootComponent());
   TorchVisual->SetMobility(EComponentMobility::Movable);
   TorchVisual->SetStaticMesh(Asset);
   TorchVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   TorchVisual->RegisterComponent();
  }
 }
 if(TorchVisual)
 {
  const auto B=TorchVisual->GetStaticMesh()->GetBounds();
  const double S=65./FMath::Max(1.,2.*B.BoxExtent.Z);
  TorchVisual->SetWorldScale3D(FVector(S));
  TorchVisual->SetWorldLocationAndRotation(Grip+FVector(0,0,18)-B.Origin*S,FRotator::ZeroRotator);
  TorchVisual->SetVisibility(true);
 }
 TorchLight->SetWorldLocation(Grip+FVector(0,0,50));
 const double T=GetWorld()->GetTimeSeconds();
 TorchLight->SetIntensity(float(2400.+200.*FMath::Sin(T*11.)+130.*FMath::Sin(T*17.)));
 TorchLight->SetVisibility(true);
}
void ACryptHero::UpdateGearVisuals()
{
 // Free both palms without changing weapon ownership or attack stats.
 const bool HandsBusy=IsRiding() || IsClimbingStern() || IsCastingMotion();
 UpdateSwordVisual();
 if(SwordBlade)SwordBlade->SetHiddenInGame(HandsBusy);
 for(UStaticMeshComponent* Piece : {SwordVisual,WeaponHead,WeaponGrip})
  if(Piece)Piece->SetHiddenInGame(HandsBusy);
 const auto Update=[&](UStaticMeshComponent*& Part,const TCHAR* Name,bool bShown,FVector At,FRotator Rotation)
 {
  if(!bShown)
  {
   if(Part) Part->SetVisibility(false);
   return;
  }
  if(!Part)
  {
   const FString Path=FString::Printf(TEXT("/Game/Characters/Town/DungeonAssets/%s.%s"),Name,Name);
   auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
   if(!Asset) return;
   Part=NewObject<UStaticMeshComponent>(this);
   AddInstanceComponent(Part);
   Part->SetupAttachment(GetRootComponent());
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetStaticMesh(Asset);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->RegisterComponent();
  }
  Part->SetVisibility(true);
  Part->SetWorldLocationAndRotation(At,Rotation);
 };
 const FVector Forward=GetActorForwardVector();
 const FRotator Facing(0,GetActorRotation().Yaw-90,0);
 const FVector Chest=GetMesh()->DoesSocketExist(TEXT("chest"))?GetMesh()->GetSocketLocation(TEXT("chest")):
  GetActorLocation()+FVector(0,0,38);
 const FVector Grip=GetMesh()->DoesSocketExist(TEXT("hand_L"))?GetMesh()->GetSocketLocation(TEXT("hand_L")):
  GetActorLocation()+Forward*36-GetActorRightVector()*28;
 const bool bBow=VisibleWeapon()==ECryptWeapon::Bow && ChopTime<=0.f;
 Update(BowVisual,TEXT("HeroBow"),bBow && !HandsBusy,Grip,FRotator(-20,Facing.Yaw,0));
 Update(ArmorVisual,TEXT("HeroArmor"),LootArmor!=INDEX_NONE,Chest+Forward*8,Facing);
 Update(QuiverVisual,TEXT("HeroQuiver"),bBow,Chest-Forward*21+GetActorRightVector()*13,FRotator(0,Facing.Yaw,23));
}

void ACryptHero::FireBow(bool bPrecise,FVector ShotStart,FVector ShotDirection)
{
 if(Arrows[ArrowType]<=0)
 {
  AppendEvent(TEXT("No arrows of this type."));
  AttackCooldown=.5f;
  return;
 }
 if(Stamina<8.f*(1.f-Bonus(CryptSkills::Id::Breath))) return;
 const double Range=2150.*(1.+Bonus(CryptSkills::Id::Range));
 const FVector Start=bPrecise?ShotStart:GetActorLocation()+FVector(0,0,26);
 const FVector Aim=bPrecise?ShotDirection:GetActorForwardVector();
 ACryptMonster* Target=nullptr;
 double Nearest=FMath::Square(Range);
 for(TActorIterator<ACryptMonster> It(GetWorld());!bPrecise && It;++It)
 {
  if(It->GetRemainingHealth()<=0.f) continue;
  const FVector Offset=It->GetActorLocation()-Start;
  const double Distance=Offset.SizeSquared();
  if(Distance<Nearest && FVector::DotProduct(Aim,Offset.GetSafeNormal())>.89 && CombatVisible(this,*It))
  {
   Target=*It;
   Nearest=Distance;
  }
 }
 const FVector Desired=Target?Target->GetActorLocation():Start+Aim*Range;
 FCollisionQueryParams Query;
 Query.AddIgnoredActor(this);
 FHitResult Hit;
 const bool bHit=GetWorld()->LineTraceSingleByChannel(Hit,Start,Desired,ECC_Visibility,Query);
 // Clip the resident ray at the first wall or monster. A manually aimed
 // arrow can hit someone in front of either. Keep automatic monster lock.
 FVector Impact=bHit?Hit.ImpactPoint:Desired;
 FVector ResidentPoint=Impact;
 AActor* Resident=nullptr;
 if(!bGuestSession && !bLeaving && (bPrecise || !Target))
  Resident=TownCombat::ArrowTarget(this,Start,Impact,ResidentPoint);
 if(Resident)Impact=ResidentPoint;
 const int32 FiredType=ArrowType;
 if(Bonus(CryptSkills::Id::Quiver)<=0.f || FMath::FRand()>=Bonus(CryptSkills::Id::Quiver)) --Arrows[FiredType];
 StopSneaking();
 VeilTime=0.f;
 Stamina-=8.f*(1.f-Bonus(CryptSkills::Id::Breath));
 AttackCooldown=.62f*(1.f-Bonus(CryptSkills::Id::Draw));
 PlayOceanAction(OceanAttack,.50f);

 if(FiredType==2)
  SpawnFlame(Start,Impact,9.,.35f,false,0.f,true);
 else if(auto* Streak=GetWorld()->SpawnActor<AStaticMeshActor>((Start+Impact)*.5,(Impact-Start).Rotation()))
 {
  auto* ArrowTrail=Streak->GetStaticMeshComponent();
  ArrowTrail->SetMobility(EComponentMobility::Movable);
  ArrowTrail->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
  ArrowTrail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Streak->SetActorScale3D(FVector(FMath::Max(.02,FVector::Dist(Start,Impact)/100.),.018,.018));
  Streak->SetLifeSpan(.095f);
 }
 if(Resident)
 {
  const ECryptDamage Element=FiredType==2?ECryptDamage::Fire:FiredType==1?ECryptDamage::Poison:ECryptDamage::Physical;
  if(TownCombat::Hurt(this,Resident,WeaponDamage(),Element) && FiredType==2)
   SpawnFlame(Impact,Impact+FVector(0,0,28),13.,.55f,true,.35f);
  return; // Do not also hit a monster or ignite a wall behind the resident.
 }
 ACryptMonster* Victim=bHit?Cast<ACryptMonster>(Hit.GetActor()):Target;
 if(Victim && Victim->TakeHit(WeaponDamage(),GetDexterity()+GetTraining().Value(CryptSkills::Id::Aim),ECryptDamage::Physical))
 {
  using Skill=CryptSkills::Id;
  TriggerSkill(Skill::Bow,Victim);
  if(bPrecise) TriggerSkill(Skill::Aim,Victim);
  if(FVector::DistSquared(Start,Impact)>900.*900.) TriggerSkill(Skill::Range,Victim);
  TriggerSkill(Skill::Draw,Victim);
  TriggerSkill(Skill::Breath,Victim);
  if(FiredType==0) { TriggerSkill(Skill::Quiver,Victim); return; }
  Victim->ApplyArrowEffect(FiredType==2);
  if(FiredType==2) SpawnFlame(Impact,Impact+FVector(0,0,28),13.,.55f,true,.35f);
  AppendEvent(FiredType==2?TEXT("Fire arrow ignited the enemy."):TEXT("Poison arrow struck the enemy."));
 }
 if(FiredType==2 && bHit && Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(TEXT("FlammableBuilding")))
  IgniteBuilding(Impact+Hit.ImpactNormal*8.);
}

void ACryptHero::IgniteBuilding(FVector Position)
{
 SpawnFlame(Position,Position+FVector(0,0,55),32.,7.f,true,.35f);
 AppendEvent(TEXT("Fire arrow set the building alight."));
}

void ACryptHero::SpawnFlame(FVector Start,FVector End,double Radius,float Duration,bool bRising,float Delay,bool bArrow)
{
 auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!Cone || !Cube || !Base) return;

 auto& Flame=Flames.AddDefaulted_GetRef();
 Flame.Start=Start;
 Flame.End=End;
 Flame.Radius=Radius;
 Flame.Duration=Duration;
 Flame.Age=-Delay;
 Flame.bRising=bRising;
 for(int32 Index=0;Index<12+int32(bArrow);++Index)
 {
  const bool bShaft=Index==12;
  const bool bEmber=Index>=7 && !bShaft;
  auto* Part=GetWorld()->SpawnActor<AStaticMeshActor>(Start,FRotator::ZeroRotator);
  Flame.Parts.Add(Part);
  if(!Part) continue;
  Part->SetActorHiddenInGame(true);
  Part->SetLifeSpan(Delay+Duration+.10f);
  auto* FlameMesh=Part->GetStaticMeshComponent();
  FlameMesh->SetMobility(EComponentMobility::Movable);
  FlameMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  FlameMesh->SetCastShadow(false);
  FlameMesh->SetStaticMesh(bEmber || bShaft ? Cube : Cone);
  auto* Tint=UMaterialInstanceDynamic::Create(Base,Part);
  const FLinearColor Color=bShaft?FLinearColor(.25f,.12f,.045f)
   :Index<2?FLinearColor(1.f,.89f,.42f)
   :Index<5?FLinearColor(1.f,.45f,.065f):FLinearColor(.92f,.14f,.016f);
  Tint->SetVectorParameterValue(TEXT("Color"),Color);
  FlameMesh->SetMaterial(0,Tint);
 }
}

void ACryptHero::UpdateFlames(float DeltaSeconds)
{
 for(int32 Effect=Flames.Num()-1;Effect>=0;--Effect)
 {
  auto& Flame=Flames[Effect];
  Flame.Age+=DeltaSeconds;
  if(Flame.Age<0.f) continue;
  if(Flame.Age>=Flame.Duration)
  {
   for(const auto& Part : Flame.Parts)
    if(Part.IsValid()) Part->Destroy();
   Flames.RemoveAtSwap(Effect);
   continue;
  }
  const double Progress=Flame.Age/Flame.Duration;
  const FVector Travel=(Flame.End-Flame.Start).GetSafeNormal();
  const FVector Axis=Flame.bRising?FVector::UpVector:-Travel;
  FVector Side,Across;
  Axis.FindBestAxisVectors(Side,Across);
  const FVector Head=Flame.bRising?Flame.Start:FMath::Lerp(Flame.Start,Flame.End,Progress);
  const double Fade=FMath::Min(1.,(1.-Progress)*6.);
  for(int32 Index=0;Index<Flame.Parts.Num();++Index)
  {
   auto* Part=Flame.Parts[Index].Get();
   if(!Part) continue;
   Part->SetActorHiddenInGame(false);
   if(Index==12)
   {
    Part->SetActorLocationAndRotation(Head-Travel*17.,Travel.Rotation());
    Part->SetActorScale3D(FVector(.36,.015,.015));
    continue;
   }
   const double Phase=Index*2.39996;
   const FVector Radial=FMath::Cos(Phase)*Side+FMath::Sin(Phase)*Across;
   const double Flutter=.78+.22*FMath::Sin(Flame.Age*(19.+Index*1.7)+Phase);
   const double Radius=Flame.Radius*Fade;
   if(Index>=7)
   {
    const double Drift=FMath::Frac(Flame.Age*(4.5+Index*.21)+Index*.137);
    Part->SetActorLocationAndRotation(Head+Axis*(Radius*5.*Drift)+Radial*Radius*(.3+Drift),
       FRotationMatrix::MakeFromZ(Axis+Radial*.4).Rotator());
    Part->SetActorScale3D(FVector(.12,.12,.33)*(Radius/100.)*(1.-.7*Drift));
    continue;
   }
   const double Width=Radius*(Index<2?.38:.50)*Flutter;
   const double Length=Radius*(Index<2?2.2:2.8)*Flutter;
   const FVector Sway=Across*(.14*FMath::Sin(Flame.Age*14.+Phase));
   const FVector Direction=(Axis+Radial*(Index<2?.08:.38)+Sway).GetSafeNormal();
   const FVector TongueBase=Head+Radial*Radius*(Index<2?.12:.28);
   Part->SetActorLocationAndRotation(TongueBase+Direction*Length*.42,FRotationMatrix::MakeFromZ(Direction).Rotator());
   Part->SetActorScale3D(FVector(Width,Width,Length)/100.);
  }
 }
}

void ACryptHero::AddBomb()
{
 if(BombCount<999) { ++BombCount; AppendEvent(TEXT("Found a bomb.")); }
}
void ACryptHero::BuyBomb()
{
 if(MerchantId==INDEX_NONE || FindMerchant()!=MerchantId) return;
 if(TreasureCount<10 || BombCount>=999) { InspectedItem=TEXT("Cannot purchase bomb."); return; }
 TreasureCount-=10; AddBomb(); InspectedItem=TEXT("Bomb purchased (10 gold).");
}
void ACryptHero::UseBomb(bool bThrown)
{
 if(bInventoryOpen || IsSeated() || bLeaving || Health<=0.f)return;
 if(BombCount<=0){AppendEvent(TEXT("No bombs in backpack."));return;}
 if(BurningBomb.IsValid()){AppendEvent(TEXT("A fuse is already burning."));return;}
 if(IsRiding() || IsSailing() || IsClimbingStern() || bSwimmingPool || !GetCharacterMovement()->IsMovingOnGround())
 {
  AppendEvent(TEXT("Stand on solid ground to set a bomb."));return;
 }
 // Capture the reachable seal now. Moving away cannot redirect the blast.
 AActor* Seal=bThrown?nullptr:FindSecret();
 const bool bFloor=Seal && Seal->ActorHasTag(TEXT("CastleHiddenFloor"));
 const int32 Door=!Seal?INDEX_NONE:(bFloor?30:FCString::Atoi(*Seal->Tags[1].ToString()));
 BurningBomb=PassageBlast::Plant(this,bFloor,
  [Hero=TWeakObjectPtr<ACryptHero>(this),Target=TWeakObjectPtr<AActor>(Seal),bThrown](FVector Blast)
  {
   auto* LocalHero=Hero.Get();
   if(!LocalHero)return;
   LocalHero->BurningBomb.Reset();
   // Both thrown and planted charges report their final position once,
   // before the panel opens or structural damage removes any cover.
   if(!LocalHero->bGuestSession && !LocalHero->bLeaving)
    TownCombat::Blast(LocalHero,Blast,300.,80.f);
   AActor* Panel=bThrown?LocalHero->FindSecret(&Blast):Target.Get();
   if(!Panel || Panel->IsHidden() || LocalHero->bGuestSession || LocalHero->bLeaving)return;
   const bool bOpenFloor=Panel->ActorHasTag(TEXT("CastleHiddenFloor"));
   if(bOpenFloor)LocalHero->bCastlePassageOpen=true;
   else if(Panel->Tags.Num()>=2)LocalHero->OpenSecrets.Add(FCString::Atoi(*Panel->Tags[1].ToString()));
   else return;
   Panel->SetActorHiddenInGame(true);
   Panel->SetActorEnableCollision(false);
   LocalHero->AppendEvent(bOpenFloor?TEXT("The floor breaks away. Stairs lead down."):TEXT("A breach opens in the dungeon wall."));
  },bThrown);
 if(!BurningBomb.IsValid()){AppendEvent(TEXT("No clear footing. Bomb kept."));return;}
 StopSneaking();
 VeilTime=0.f;
 --BombCount;
 if(bGuestSession && Seal)
 {
  // Validate the guest's position on the host before they retreat.
  GuestBombSeal=Seal;
  GuestBlastUntil=GetWorld()->GetTimeSeconds()+PassagePlan::FuseSeconds+1.5;
  SendVisit(CoopNet::Action::Passage,PassagePlan::TimedPassage+Door);
 }
 AppendEvent(TEXT("Fuse lit. Three seconds to move away."));
}

float ACryptHero::PlayPubVoice(const TCHAR* Speaker,const TCHAR* Cue)
{
 const FString Name=FString::Printf(TEXT("%s_%s"),Speaker,Cue);
 const FString Path=FString::Printf(TEXT("/Game/Environment/GildedCrown/Runtime/Dialogue/%s.%s"),*Name,*Name);
 auto* Voice=LoadObject<USoundBase>(nullptr,*Path);
 if(!Voice) return 0.f;
 const FName SpeakerTag(Speaker);
 for(TActorIterator<ASkeletalMeshActor> It(GetWorld());It;++It)
 {
  if(!It->ActorHasTag(SpeakerTag)) continue;
  UGameplayStatics::PlaySoundAtLocation(this,Voice,It->GetActorLocation()+FVector(0,0,105),
     MasterVolume*EffectsVolume);
  return Voice->GetDuration();
 }
 return 0.f;
}
void ACryptHero::TryPubWelcome()
{
 const FVector Location=GetActorLocation();
 if(FMath::Abs(Location.X-CryptWorld::GildedCrownX)>535 ||
    FMath::Abs(Location.Y-(CryptWorld::GildedCrownY+480.))>825 ||
    FMath::Abs(Location.Z)>215) return;
 bHeardPubWelcome=true;
 PlayPubVoice(TEXT("Bartender"),TEXT("Greeting"));
 AppendEvent(TEXT("Gilded Crown voices: Dillon Becker and Alba MacKenna (CC BY 4.0)."));
 AppendEvent(TEXT("Voice license: creativecommons.org/licenses/by/4.0/. Clips resampled and leveled."));
}
void ACryptHero::TickPoker(float DeltaSeconds)
{
 const int32 Seat=Poker.round.actor;
 if(Poker.complete||Seat<=0) return;
 PokerDelay+=DeltaSeconds;
 if(PokerDelay<PokerTurnInterval) return;
 PokerDelay=0.f;
 PokerTurnInterval=.65f;
 const auto Before=Poker.round.seats[Seat];
 const int32 ToCall=FMath::Max(0,Poker.round.current-Before.street);
 Poker.NPC([](int n){return FMath::RandRange(0,n-1);});
 const auto& After=Poker.round.seats[Seat];
 const TCHAR* Cue=nullptr;
 const uint8 Mask=1u<<(Seat-1);
 if(!(PubPlayerGreetings&Mask))
 {
  PubPlayerGreetings|=Mask;
  Cue=TEXT("Greeting");
 }
 else if(FMath::RandRange(0,2)==0)
 {
  if(After.folded) Cue=TEXT("Decline");
  else if(After.total-Before.total>ToCall) Cue=TEXT("Accept");
 }
 if(Cue)
 {
  const float Duration=PlayPubVoice(CryptWorld::GildedCrownPlayers[Seat-1],Cue);
  PokerTurnInterval=FMath::Max(PokerTurnInterval,Duration+.12f);
 }
}
AActor* ACryptHero::FindAudienceSeat() const
{
 const FVector Here=GetActorLocation();
 constexpr double Reach=110.;
 const auto Middle=CrownService::audienceSeat(0);
 const auto LastChair=CrownService::audienceSeat(CrownService::SeatPairs);
 if(IsSeated() || bInventoryOpen || StrikeDuration>0.f || Health<=0.f ||
    FMath::Abs(Here.X-CryptWorld::GildedCrownX-Middle.x)>Reach ||
    FMath::Abs(Here.Y-CryptWorld::GildedCrownY-Middle.y)>LastChair.y-Middle.y+Reach ||
    !GetCharacterMovement()->IsMovingOnGround()) return nullptr;
 const double Feet=Here.Z-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 AActor* Nearest=nullptr;
 double Best=FMath::Square(Reach);
 for(TActorIterator<ATargetPoint> It(GetWorld());It;++It)
 {
  if(!It->ActorHasTag(TEXT("GildedCrownAudience"))) continue;
  const FVector Chair=It->GetActorLocation();
  const double Dist=FVector::DistSquared2D(Here,Chair);
  if(Dist<Best && FMath::Abs(Feet-Chair.Z)<12.)
  {
   Nearest=*It;
   Best=Dist;
  }
 }
 return Nearest;
}
AActor* ACryptHero::FindPokerSeat() const
{
 for(TActorIterator<AActor> It(GetWorld());It;++It)
  if((It->ActorHasTag(TEXT("GildedCrownSeat")) || It->ActorHasTag(TEXT("GildedCrownDiceSeat"))) && It->GetRootComponent() &&
     FVector::DistSquared2D(GetActorLocation(),It->GetActorLocation())<FMath::Square(115.) &&
     FMath::Abs(GetActorLocation().Z-It->GetActorLocation().Z)<180.) return *It;
 return nullptr;
}
void ACryptHero::RefreshCrownDiceMeshes()
{
 // Face normals match the six physical dice faces created in CryptSettlements.
 const FVector Normals[]={FVector::UpVector,FVector::ForwardVector,FVector::RightVector,
  -FVector::RightVector,-FVector::ForwardVector,-FVector::UpVector};
 for(TActorIterator<AActor> It(GetWorld());It;++It)
 {
  if(!It->ActorHasTag(TEXT("GildedCrownPhysicalDie")))continue;
  for(int32 D=0;D<5;++D)
  {
   if(!It->ActorHasTag(FName(*FString::Printf(TEXT("CrownDie%d"),D))))continue;
   const int32 Value=DiceGame.dice[D]>0?DiceGame.dice[D]:D+1;
   const FQuat Rotation=FQuat::FindBetweenNormals(Normals[FMath::Clamp(Value,1,6)-1],FVector::UpVector);
   It->SetActorRotation(Rotation,ETeleportType::TeleportPhysics);
   break;
  }
 }
}
void ACryptHero::StartPoker()
{
 auto* Seat=FindPokerSeat();if(!Seat)return;
 const bool bJoinDice=Seat->ActorHasTag(TEXT("GildedCrownDiceSeat"));
 if(!bJoinDice && TreasureCount<50){AppendEvent(TEXT("Poker buy-in requires 50 gold."));return;}
 bDiceGame=bJoinDice;
 if(bDiceGame){DiceGame.start();RefreshCrownDiceMeshes();}
 else {TreasureCount-=50;Poker.Start([](int n){return FMath::RandRange(0,n-1);},PokerButton++,50);}
 bPokerOpen=true;PokerDelay=0;
 PokerRaiseTarget=0;bPokerRaiseEntry=false;PokerRaiseDigits.Reset();
 PokerTurnInterval=bDiceGame?.65f:FMath::Max(.65f,PlayPubVoice(TEXT("Bartender"),TEXT("Offer"))+.12f);
 const FVector SeatLocation=Seat->GetActorLocation();
 PokerTableSurface=bDiceGame?SeatLocation+Seat->GetActorForwardVector()*86.:FVector(CryptWorld::GildedCrownX,
  CryptWorld::GildedCrownY+CryptWorld::GildedCrownTableOffsetY,SeatLocation.Z);
 bPokerFurnished=Seat->ActorHasTag(TEXT("GildedCrownFurnished"));
 const double FeltAboveFloor=bDiceGame?81.:CryptWorld::GildedCrownFeltHeight(bPokerFurnished);
 const double CapsuleHalfHeight=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
 const FVector SeatedLocation=SeatLocation+Seat->GetActorRightVector()*5.+FVector(0,0,10.+CapsuleHalfHeight-FeltAboveFloor);
 SitDown(SeatedLocation,Seat->GetActorRotation());
}
void ACryptHero::SitDown(const FVector& Location,const FRotator& Facing)
{
 EndBowAim(false);
 CancelSwordInput();
 bInventoryOpen=false;
 SeatExit=GetActorLocation();
 SeatExitRotation=GetActorRotation();
 bSeatWasHidden=IsHidden();
 ConsumeMovementInputVector();
 if(auto* PC=Cast<APlayerController>(GetController())) { PC->FlushPressedKeys(); PC->SetVirtualJoystickVisibility(false); }
 GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->DisableMovement();
 if(bWatchingStage)
 {
  SetActorEnableCollision(false);
  SetRestGearHidden(true);
 }
 SetActorLocationAndRotation(Location,Facing,false,nullptr,ETeleportType::TeleportPhysics);
 if(OceanPokerSit && GetMesh()->GetSkeletalMeshAsset() &&
    GetMesh()->GetSkeletalMeshAsset()->GetSkeleton()==OceanPokerSit->GetSkeleton())
  StartOceanClip(OceanPokerSit,true,0.f,.12f);
 else
  SetActorHiddenInGame(true);
}
bool ACryptHero::CanPokerRaise() const
{
 const auto& R=Poker.round;
 const auto& S=R.seats[0];
 if(Poker.complete || R.actor!=0 || S.folded || S.stack<=0 || S.street+S.stack<=R.current) return false;
 if(S.lastActedBet>=0 && R.current-S.lastActedBet<R.minRaise) return false;
 for(int32 I=1;I<6;++I) if(R.Active(I)) return true;
 return false;
}
int32 ACryptHero::PokerMaxRaiseTarget() const
{
 return Poker.round.seats[0].street+Poker.round.seats[0].stack;
}
int32 ACryptHero::PokerMinRaiseTarget() const
{
 return FMath::Min(PokerMaxRaiseTarget(),Poker.round.current+Poker.round.minRaise);
}
int32 ACryptHero::GetPokerRaiseTarget() const
{
 return FMath::Clamp(PokerRaiseTarget,PokerMinRaiseTarget(),PokerMaxRaiseTarget());
}
void ACryptHero::PokerRaiseInput(int32 Choice)
{
 if(!CanPokerRaise()){bPokerRaiseEntry=false;return;}
 if(bPokerRaiseEntry)
 {
  if(Choice==11)
  {
   if(!PokerRaiseDigits.IsEmpty())
    PokerRaiseTarget=FMath::Clamp(FCString::Atoi(*PokerRaiseDigits),PokerMinRaiseTarget(),PokerMaxRaiseTarget());
   bPokerRaiseEntry=false;
  }
  else if(Choice==9) { if(!PokerRaiseDigits.IsEmpty()) PokerRaiseDigits.LeftChopInline(1); }
  else if(PokerRaiseDigits.Len()<9 && Choice>=0 && Choice<=10)
   PokerRaiseDigits.AppendChar(TCHAR('0'+(Choice==10?0:Choice+1)));
  return;
 }
 if(Choice==1){PokerRaiseDigits.Reset();bPokerRaiseEntry=true;return;}
 if(Choice==0 || Choice==2)
  PokerRaiseTarget=FMath::Clamp(GetPokerRaiseTarget()+(Choice==0?-1:1),PokerMinRaiseTarget(),PokerMaxRaiseTarget());
}
void ACryptHero::PokerAction(int32 Choice)
{
 using namespace GildedCrown;
 if(Poker.complete)
 {
  if(Choice==5){LeavePoker();return;}
  if(Choice==4&&Poker.round.seats[0].stack>0){int stack=Poker.round.seats[0].stack;Poker.Start([](int n){return FMath::RandRange(0,n-1);},PokerButton++,stack);}
  return;
 }
 if(Poker.round.actor!=0)return;
 auto& r=Poker.round;int due=r.current-r.seats[0].street;
 if(Choice==0)Poker.Act(0,Action::Fold);
 if(Choice==1&&due<=0)Poker.Act(0,Action::Check);
 if(Choice==2&&due>0&&r.seats[0].stack>0)Poker.Act(0,Action::Call);
 if(Choice==3&&CanPokerRaise()) Poker.Act(0,Action::RaiseTo,GetPokerRaiseTarget());
 PokerRaiseTarget=0;bPokerRaiseEntry=false;PokerRaiseDigits.Reset();
}
void ACryptHero::LeavePoker()
{
 if(!bPokerOpen)return;
 if(!bDiceGame && !Poker.complete){AppendEvent(TEXT("Finish the current hand before leaving."));return;}
 if(!bDiceGame)TreasureCount+=Poker.round.seats[0].stack;
 bDiceGame=false;bPokerOpen=false;
 StandUpFromSeat();
}
void ACryptHero::StandUpFromSeat()
{
 if(auto* PC=Cast<APlayerController>(GetController())) { PC->FlushPressedKeys(); PC->SetVirtualJoystickVisibility(true); }
 SetActorLocationAndRotation(SeatExit,SeatExitRotation,false,nullptr,ETeleportType::TeleportPhysics);
 if(bWatchingStage)
 {
  bWatchingStage=false;
  SetActorEnableCollision(true);
  SetRestGearHidden(false);
 }
 SetActorHiddenInGame(bSeatWasHidden);
 if(OceanIdle)
 {
  StartOceanClip(OceanIdle,true,0.f,.12f);
  ActiveOceanAnimation=OceanIdle;
  OceanActionTime=0.f;
 }
 GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
