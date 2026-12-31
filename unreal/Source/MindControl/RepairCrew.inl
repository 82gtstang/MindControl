// Included at global scope by TownRepairs.cpp. These temporary residents have
// no shop, quest, stock, patrol or collision tags from the permanent cast.
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "CryptSettlements.h"
#include "RavenMarket.h"
#include "TownLabels.h"
#include "ProceduralMeshComponent.h"
#include <initializer_list>

struct FRepairCrew
{
private:
 struct FWorker
 {
  RavenFair::FPlayer Resident;
  TWeakObjectPtr<UProceduralMeshComponent> Tool;
  FString Caption;
  FVector Street=FVector::ZeroVector;
  double Heading=0.,Last=-1.,HeightZ=0.;
 };
 FWorker Workers[2];
 FVector Threshold=FVector::ZeroVector,Out=FVector::ForwardVector,Side=FVector::RightVector;
 double Span=0.;

 // Use the fair's stance, walk and upper-body solver on the two dedicated
 // local trade rigs. Their imported skin, clothing and eyes remain intact.
 static bool Hire(UWorld* World,FVector Street,int32 Job,RavenFair::FPlayer& Resident)
 {
  const TCHAR* Craft=Job?TEXT("Stonemason"):TEXT("Carpenter");
  const FString Root=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/Fair_%s/"),Craft);
  const FString Asset=Root+FString::Printf(TEXT("Fair_%s.Fair_%s"),Craft,Craft);
  auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*Asset);
  auto* Walk=LoadObject<UAnimSequence>(nullptr,*(Root+TEXT("Walk_Fast_Loop.Walk_Fast_Loop")));
  if(!Mesh || !Walk || Walk->GetPlayLength()<=0.f)
  {
   UE_LOG(LogTemp,Error,TEXT("Dedicated repair rig or walk missing: %s"),Craft);
   return false;
  }
  auto* Person=World->SpawnActor<ASkeletalMeshActor>(Street,FRotator::ZeroRotator);
  if(!Person)return false;
  auto* Body=Person->GetSkeletalMeshComponent();
  Body->SetMobility(EComponentMobility::Movable);
  Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Body->SetCanEverAffectNavigation(false);
  Body->SetSkeletalMesh(Mesh);
  Body->SetCastShadow(true);
  Body->SetAnimInstanceClass(UGildedCrownAnimInstance::StaticClass());
  auto* Anim=Cast<UGildedCrownAnimInstance>(Body->GetAnimInstance());
  if(!Anim){Person->Destroy();return false;}
  Resident.Role=3;
  Resident.Height=Job?169.:179.;
  Resident.Fit.Measure(Mesh,Resident.Height,CryptSettlements::ServiceMeshOffset(Mesh));
  Anim->InitializeMarket(Walk,Resident.Fit.Align,true);
  Person->SetActorScale3D(FVector(Resident.Fit.Scale));
  Resident.Actor=Person;
  Resident.Active=true;
  Resident.SetActive(false);
  return true;
 }

 // One small, uncollidable tool per worker. Oak haft, leather binding, forged
 // collars and either a tapered peen or a broad stone-dressing face. The hand
 // drives translation, while the world-space swing stays independent of the
 // import's bone axes. All tool dimensions are centimetres.
 static void Equip(FWorker& Worker,bool bMason)
 {
  auto* Person=Worker.Resident.Actor.Get();
  auto* Body=Person->GetSkeletalMeshComponent();
  FName Grip=NAME_None;
  for(int32 I=0;I<Body->GetNumBones();++I)
  {
   const FName Bone=Body->GetBoneName(I);
   const FString Key=Bone.ToString().ToLower().Replace(TEXT("_"),TEXT("")).Replace(TEXT("."),TEXT("")).Replace(TEXT("-"),TEXT(""));
   if(Key.EndsWith(TEXT("handr"))){Grip=Bone;break;}
  }
  if(Grip==NAME_None)return;
  auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_FleetLivery.M_FleetLivery"));
  if(!Finish)return;
  auto* Tool=NewObject<UProceduralMeshComponent>(Person);
  Person->AddInstanceComponent(Tool);
  Tool->SetupAttachment(Body,Grip);
  Tool->SetMobility(EComponentMobility::Movable);
  Tool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Tool->SetCanEverAffectNavigation(false);
  Tool->SetAbsolute(false,true,true);
  Tool->SetCastShadow(false);
  Tool->SetMaterial(0,Finish);
  Tool->RegisterComponent();
  TArray<FVector> Points,Normals;
  TArray<FVector2D> UV;
  TArray<FLinearColor> Colors;
  TArray<int32> Faces;
  const FLinearColor Oak(.34f,.145f,.048f,.08f),Hide(.095f,.034f,.012f,.32f);
  const FLinearColor Steel(.11f,.12f,.135f,.65f),Edge(.32f,.31f,.29f,.65f);
  const double Neck=bMason?24.:29.;
  struct FBand{double At,W,D;FLinearColor Dye;};
  const auto Shape=[&](bool bHead,std::initializer_list<FBand> Bands)
  {
   constexpr int32 Count=12;
   const int32 Base=Points.Num();
   for(const auto& Ring:Bands)
   {
    const int32 Start=Points.Num();
    for(int32 I=0;I<Count;++I)
    {
     const double A=I*RavenFair::Tau/Count;
     const double X=FMath::Cos(A),Y=FMath::Sin(A);
     const double Flank=bHead?1./FMath::Pow(X*X*X*X+Y*Y*Y*Y,.25):1.;
     const double U=Ring.W*X*Flank,V=Ring.D*Y*Flank;
     Points.Add(bHead?FVector(Ring.At,U,Neck+V):FVector(U,V,Ring.At));
     Normals.Add(bHead?FVector(0.,X*X*X,Y*Y*Y).GetSafeNormal():FVector(X,Y,0.));
     UV.Add(FVector2D(.016*Ring.At,.028+.13*I/Count));
     Colors.Add(Ring.Dye);
     if(Start!=Base)
     {
      const int32 J=Start+I,K=Start+(I+1)%Count;
      Faces.Append({J-Count,J,K-Count,K-Count,J,K});
     }
    }
   }
   const int32 End=Points.Num()-Count;
   for(int32 J=1;J<Count-1;++J)
    Faces.Append({Base,Base+J,Base+J+1,End,End+J+1,End+J});
  };
  Shape(false,{{-9.,1.4,1.25,Oak},{-8.,1.75,1.5,Oak},{-6.8,1.5,1.32,Hide},
               {6.,1.4,1.24,Hide},{6.6,1.36,1.19,Oak},{Neck-6.,1.8,1.45,Oak},
               {Neck-5.,1.95,1.63,Steel},{Neck-4.,1.95,1.63,Edge},{Neck,1.65,1.42,Steel}});
  if(bMason)Shape(true,{{-8.2,3.1,3.2,Edge},{-7.7,3.6,3.7,Steel},{-.4,3.3,3.7,Steel},
                        {7.7,3.6,3.7,Steel},{8.2,3.1,3.2,Edge}});
  else Shape(true,{{-10.,2.6,.38,Edge},{-8.,2.4,.74,Steel},{-2.,2.3,2.52,Steel},
                   {2.,2.45,2.62,Steel},{5.2,1.85,1.9,Steel},{7.,2.58,2.52,Steel},{7.5,2.4,2.4,Edge}});
  Tool->CreateMeshSection_LinearColor(0,Points,Faces,Normals,UV,{},{},{},Colors,{},false,false);
  Worker.Tool=Tool;
 }

 static void Name(FWorker& Worker,int32 Job,int32 Seed)
 {
  auto* Person=Worker.Resident.Actor.Get();
  auto* Mode=Person->GetWorld()->GetAuthGameMode<ACryptGameMode>();
  if(!Mode)return;
  static const char* const Names[2][8]={
    {"Alden","Hobb","Ewan","Orin","Tobin","Cedric","Willet","Edric"},
    {"Mara","Nell","Lenore","Ada","Bess","Isolde","Elsa","Tilda"}};
  const TCHAR* Trade=Job?TEXT("Local stonemason"):TEXT("Local carpenter");
  // Separate sites must not overwrite each other's HUD entries.
  for(int32 K=0;K<8;++K)
  {
   const char* Given=Names[Job][(Seed+K)%8];
   const FString Key=FString(UTF8_TO_TCHAR(Given))+TEXT("  /  ")+Trade;
   const auto* Old=Mode->NamedResidents.Find(Key);
   if(Old && Old->IsValid())continue;
   TownLabels::Register(Person,Given,Trade);
   Worker.Caption=Key;break;
  }
 }

 FVector Station(int32 Job,int32 Index)const
 {
  // Keep a clear aisle around the door. Work from opposite ends of each course.
  constexpr double Bays[2][6]={{.36,.87,.57,.98,.42,.72},{.93,.39,.78,.53,.86,.32}};
  const double Distance=FMath::Max(104.,Span*Bays[Job][Index]);
  return Threshold+Out*(Job?67.:72.)+Side*(Job?Distance:-Distance);
 }

 static FVector OnRoad(UWorld* World,FVector At,double Z)
 {
  FHitResult Ground;
  const FCollisionQueryParams Probe(SCENE_QUERY_STAT(TradeFooting),false);
  At.Z=Z;
  if(World->LineTraceSingleByChannel(Ground,At+FVector(0,0,52.),At-FVector(0,0,102.),ECC_Visibility,Probe)
     && !Ground.bStartPenetrating && Ground.ImpactNormal.Z>.71 && !Cast<ACharacter>(Ground.GetActor()))
   At.Z=Ground.ImpactPoint.Z+1.;
  return At;
 }

public:
 void Spawn(UWorld* World,FVector GroundCenter,FVector DoorFacing,double HalfWidth,double HalfDepth)
 {
  Close();
  if(!World)return;
  Out=DoorFacing.GetSafeNormal2D();
  if(Out.IsNearlyZero())Out=FVector::ForwardVector;
  Side=FVector::CrossProduct(FVector::UpVector,Out);
  Threshold=GroundCenter+Out*HalfDepth;
  Span=FMath::Clamp(HalfWidth*.81,183.,540.);
  const int32 Seed=FMath::Abs(FMath::RoundToInt(GroundCenter.X*.013+GroundCenter.Y*.009))%8;
  for(int32 J=0;J<2;++J)
  {
   auto& W=Workers[J];
   if(!Hire(World,Threshold,J,W.Resident))continue;
   auto* Person=W.Resident.Actor.Get();
   Person->Tags.Add(TEXT("LocalRepairCrew"));
   Person->Tags.Add(J?TEXT("Stonemason"):TEXT("Carpenter"));
   Name(W,J,Seed);
   Equip(W,J==1);
   // Approach from the street on the door side. Stop the approach short
   // of a solid obstruction instead of routing through the next building.
   const FVector Start=Station(J,0);
   const FVector Desired=Start+Out*(J?628.:679.)+Side*(J?134.:-186.);
   W.Street=Desired;
   FCollisionQueryParams Probe(SCENE_QUERY_STAT(TradeArrival),false,Person);
   FHitResult Obstacle;
   const FVector Lift(0.,0.,93.);
   if(World->SweepSingleByChannel(Obstacle,Start+Lift,Desired+Lift,FQuat::Identity,
        ECC_Visibility,FCollisionShape::MakeSphere(27.f),Probe) && !Obstacle.bStartPenetrating)
    W.Street=FMath::Lerp(Start,Desired,FMath::Max(0.,double(Obstacle.Time)-.025));
   W.HeightZ=GroundCenter.Z;
  }
 }

 void Tick(double Seconds)
 {
  if(Seconds<4.)return;
  if(Seconds>=82.){Close();return;}
  for(int32 J=0;J<2;++J)
  {
   auto& W=Workers[J];
   auto* Person=W.Resident.Actor.Get();
   if(!Person)continue;
   const double Dt=W.Last<0.?0.:FMath::Clamp(Seconds-W.Last,0.,.2);
   const double Begin=4.+J*.29;
   if(Seconds<Begin)continue;
   const FVector Start=Station(J,0);
   FVector Feet=Start,Direction=-Out;
   double Walked=0.,Speed=0.,Work=0.,Hit=0.,Lift=0.;
   // Distance and its exact derivative drive foot phase and the walk blend.
   const auto March=[&](FVector A,FVector B,double T,double Duration)
   {
    const double U=FMath::Clamp(T/Duration,0.,1.);
    const double Ease=RavenFair::Ease(U);
    const double Distance=(B-A).Size2D();
    Feet=FMath::Lerp(A,B,Ease);
    Walked+=Distance*Ease;
    Speed=Distance*(6.*U*(1.-U))/Duration;
    if(Speed>6.)Direction=(B-A).GetSafeNormal2D();
   };
   if(Seconds<10.)March(W.Street,Start,Seconds-Begin,10.-Begin);
   else
   {
    Walked=(Start-W.Street).Size2D();
    const int32 Bay=FMath::Min(5,int32((Seconds-10.)/11.));
    for(int32 K=0;K<Bay;++K)Walked+=(Station(J,K+1)-Station(J,K)).Size2D();
    const double Time=Seconds-10.-11.*Bay;
    Feet=Station(J,Bay);
    const double Rise=8.26-.36*J;
    if(Seconds>=76.)March(Feet,W.Street,Seconds-76.,6.);
    else if(Bay<5 && Time>=Rise)March(Feet,Station(J,Bay+1),Time-Rise,11.-Rise);
    else
    {
     const double End=Bay==5?11.:Rise;
     Work=MarketGestures::action(Time,0.,.96,End-.86,End);
     const double Beat=FMath::Fmod(Time+.21*J, J?1.51:1.17)/(J?1.51:1.17);
     // Slow draw, a quick downward stroke and a short rebound. Remap the
     // calibrated reach pose, keeping the two-foot IK and spine bend intact.
     Hit=MarketGestures::action(Beat,.48,.67,.71,.95);
     Lift=MarketGestures::action(Beat,.03,.38,.48,.74);
    }
   }
   const double Desired=Direction.Rotation().Yaw;
   if(W.Last<0.)W.Heading=Desired;
   else W.Heading+=FMath::Clamp(FMath::FindDeltaAngleDegrees(W.Heading,Desired),-350.*Dt,350.*Dt);
   const FVector Road=OnRoad(Person->GetWorld(),Feet,Threshold.Z);
   if(W.Last<0.)W.HeightZ=Road.Z;
   else W.HeightZ+=(Road.Z-W.HeightZ)*(1.-FMath::Exp(-20.*Dt));
   Feet.Z=W.HeightZ;
   W.Last=Seconds;
   const double Stride=RavenFair::StepPhase(Walked,W.Resident.Height);
   const double Blend=RavenFair::WalkBlend(Speed,W.Resident.Height);
   W.Resident.Look=-Work*(.09+.09*Hit);
   const double Reach=Work*(1.68+.43*Lift+.82*Hit);
   W.Resident.Pose(Feet,W.Heading,Reach,Stride,Blend,true);
   if(W.Tool.IsValid())
   {
    const double Pitch=1.95+Work*(-1.44-.83*Lift+.80*Hit);
    W.Tool->SetWorldRotation(FRotator(0.,W.Heading,0.).Quaternion()*FQuat(FVector::RightVector,Pitch));
   }
  }
 }

 void Close()
 {
  for(auto& W:Workers)
  {
   if(auto* Person=W.Resident.Actor.Get())
   {
    if(auto* Mode=Person->GetWorld()->GetAuthGameMode<ACryptGameMode>())
    {
     const auto* Entry=Mode->NamedResidents.Find(W.Caption);
     if(Entry && Entry->Get()==Person)Mode->NamedResidents.Remove(W.Caption);
    }
    Person->Destroy();
   }
   W=FWorker{};
  }
 }
};
