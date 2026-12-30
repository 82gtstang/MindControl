#pragma once
#include "CoreMinimal.h"
#include "GuildSites.h"
#include "RavenMarket.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace GuildHall
{
inline const TCHAR* Clerk(int32 Index)
{
 static const TCHAR* const Names[]={
  TEXT("Tamsin Reed"),TEXT("Alden Pike"),TEXT("Elin Vale"),TEXT("Orin Ash"),
  TEXT("Mara Finch"),TEXT("Bram Cove"),TEXT("Willa Brook"),TEXT("Edric Frost"),
  TEXT("Iona Blackwood")};
 static_assert(UE_ARRAY_COUNT(Names)==Count);
 return Valid(Index)?Names[Index]:TEXT("Guild clerk");
}
inline void LocateRaven(const FVector& Threshold,const FVector& Outside)
{
 SetRavenDoor({Threshold.X,Threshold.Y},{Outside.X,Outside.Y},Threshold.Z);
}
inline int32 Nearest(const FVector& Hero)
{
 return DeskAt(Hero.X,Hero.Y,Hero.Z);
}

// The desk remains interactive at all times. As in the town markets, keep
// skeletal actors and their animation updates local to the visiting player.
inline void StaffDesk(AActor* Desk,int32 Index,FVector Feet,double Heading)
{
 auto* World=Desk->GetWorld();
 auto Monitor=[World,Desk,Index,Feet,Heading,Clock=FTimerHandle(),Person=TSharedPtr<RavenFair::FPlayer>()]() mutable
 {
  const auto* Hero=UGameplayStatics::GetPlayerPawn(World,0);
  const double Distance=Hero?FVector::DistSquared2D(Hero->GetActorLocation(),Feet):1.e20;
  if(Person)
  {
   if(Distance>FMath::Square(5400.))
   {
    World->GetTimerManager().ClearTimer(Clock);
    if(Person->Actor.IsValid())Person->Actor->Destroy();
    Person.Reset();
   }
   return;
  }
  if(Distance>FMath::Square(4300.))return;
  Person=MakeShared<RavenFair::FPlayer>();
  const auto Look=Index%2==0?RavenFair::Costume::Weaver:RavenFair::Costume::Trader;
  // FBodyFit measures the foot and toe direction for these market rigs.
  Person->Spawn(World,[](const USkeletalMesh*){return -90.;},
                {Look,2+Index%3,Index%2==0?169.:179.,1.},Index,false);
  if(!Person->Actor.IsValid())return;
  Person->Actor->Tags.Add(TEXT("GuildClerk"));
  auto Animate=[World,Person,Index,Feet,Heading]()
  {
   Person->Pose(Feet,Heading,RavenFair::ActionTime(World->GetTimeSeconds(),Index),0.,0.,true);
  };
  Animate();
  World->GetTimerManager().SetTimer(Clock,FTimerDelegate::CreateWeakLambda(Desk,Animate),1.f/15.f,true);
 };
 FTimerHandle Watch;
 World->GetTimerManager().SetTimer(Watch,FTimerDelegate::CreateWeakLambda(Desk,MoveTemp(Monitor)),1.f,true);
}

inline void Spawn(UWorld* World,int32 Index)
{
 if(!World || !Valid(Index))return;
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(!Cube)return;
 auto* Desk=World->SpawnActor<AActor>();
 if(!Desk)return;
 const auto S=Location(Index);
 const FRotator Facing=FVector(S.front.x,S.front.y,0.).Rotation();
 auto* Root=NewObject<USceneComponent>(Desk);
 Desk->AddInstanceComponent(Root);
 Desk->SetRootComponent(Root);
 Root->SetMobility(EComponentMobility::Static);
 Root->SetRelativeLocationAndRotation(FVector(S.door.x,S.door.y,S.ground),Facing);
 Root->RegisterComponent();
 Desk->Tags.Add(TEXT("GuildBoard"));

 enum Surface { Planks, Slate, Hidden, Walnut, Indigo, Gilt, Paper, Wax, Total };
 using Batch=UInstancedStaticMeshComponent;
 Batch* Pieces[Total]{};
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Oak.M_Raven_Oak"));
 const FLinearColor Palette[]={
  {.24f,.11f,.035f},{.23f,.22f,.21f},{0.f,0.f,0.f},{.095f,.034f,.013f},
  {.024f,.058f,.14f},{.93f,.54f,.12f},{.94f,.75f,.42f},{.6f,.028f,.01f}};
 static_assert(UE_ARRAY_COUNT(Palette)==Total);
 const auto Add=[&](Surface Finish,Box B)
 {
  auto*& Group=Pieces[Finish];
  if(!Group)
  {
   Group=NewObject<Batch>(Desk);
   Desk->AddInstanceComponent(Group);
   Group->SetupAttachment(Root);
   Group->SetMobility(EComponentMobility::Static);
   Group->SetStaticMesh(Cube);
   Group->SetCanEverAffectNavigation(false);
   Group->SetCollisionProfileName(Finish<=Hidden?TEXT("BlockAll"):TEXT("NoCollision"));
   Group->SetCullDistances(10500,14500);
   Group->SetCastShadow(Finish==Planks);
   if(Finish==Hidden)Group->SetVisibility(false);
   else if(Finish==Planks && Wood)Group->SetMaterial(0,Wood);
   else if(Base)
    if(auto* Tint=UMaterialInstanceDynamic::Create(Base,Desk))
    {
     Tint->SetVectorParameterValue(TEXT("Color"),Palette[Finish]);
     Group->SetMaterial(0,Tint);
    }
  }
  Group->AddInstance(FTransform(FRotator::ZeroRotator,FVector(B.x,B.y,B.z),FVector(B.dx,B.dy,B.dz)/100.),false);
 };
 Add(Slate,Paving);
 Add(Planks,Panel);
 Add(Planks,Counter);
 Add(Hidden,ClerkSpace);
 const auto Trim=[&](Surface Finish,double X,double Y,double Z,double D,double W,double H)
 {
  Add(Finish,{DeskX+X,Y,Step+Z,D,W,H});
 };
 // A framed oak board. Individual parchment bills have ink strokes, brass
 // tacks and a wax seal. The matching ledger rests open on the clerk's desk.
 for(double Side:{-1.,1.})
 {
  Trim(Walnut,0.,BoardY+Side*99.,118.,26.,14.,236.);
  Trim(Gilt,0.,BoardY+Side*99.,233.,28.,17.,8.);
  Trim(Walnut,36.,ClerkY+Side*71.,46.,6.,12.,91.);
  Trim(Paper,-3.,ClerkY+Side*13.,100.,33.,25.,2.);
 }
 Trim(Walnut,0.,BoardY,234.,38.,230.,10.);
 Trim(Indigo,10.,BoardY,201.,7.,185.,46.);
 for(double Z:{178.,224.})Trim(Gilt,14.,BoardY,Z,4.,186.,3.);
 Trim(Walnut,0.,ClerkY,94.,82.,168.,10.);
 Trim(Indigo,37.,ClerkY,54.,6.,128.,36.);
 for(double Z:{35.,73.})Trim(Gilt,41.,ClerkY,Z,3.,129.,3.);
 for(int J=0;J<3;++J)
 {
  const double Y=BoardY+(J-1)*58.,Z=J==1?129.:114.;
  Trim(Paper,10.,Y,Z,3.,49.,73.);
  Trim(Gilt,13.,Y,Z+30.,3.,6.,5.);
  for(int K=0;K<4;++K)Trim(Walnut,12.,Y,Z+18.-8.*K,2.,K==0?28.:37.,K==0?4.:2.);
  Trim(Wax,13.,Y+10.,Z-22.,4.,12.,12.);
 }
 for(auto* Group:Pieces)if(Group)Group->RegisterComponent();
 const auto Label=[&](const TCHAR* Words,double X,double Y,double Z,float Size)
 {
  auto* Text=NewObject<UTextRenderComponent>(Desk);
  Desk->AddInstanceComponent(Text);
  Text->SetupAttachment(Root);
  Text->SetMobility(EComponentMobility::Static);
  Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Text->SetRelativeLocation(FVector(DeskX+X,Y,Step+Z));
  Text->SetText(FText::FromString(Words));
  Text->SetHorizontalAlignment(EHTA_Center);
  Text->SetVerticalAlignment(EVRTA_TextCenter);
  Text->SetTextRenderColor(FColor(255,228,164));
  Text->SetWorldSize(Size);
  Text->SetCullDistance(6900.f);
  Text->RegisterComponent();
 };
 Label(TEXT("GUILD QUESTS"),16.,BoardY,201.,22.f);
 Label(Clerk(Index),43.,ClerkY,54.,13.f);
 const auto P=S.at(ClerkX,ClerkY);
 StaffDesk(Desk,Index,FVector(P.x,P.y,S.ground+Step),Facing.Yaw);
}
}
