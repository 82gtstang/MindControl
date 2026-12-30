#pragma once
#include "CoreMinimal.h"
#include "StableSites.h"
#include "BlenderScenery.h"
#include "RidingHorse.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace TownStables
{
inline int32 Nearest(const FVector& HeroLocation)
{
 return ShopAt(HeroLocation.X,HeroLocation.Y,HeroLocation.Z);
}
inline FVector Pickup(int32 Index)
{
 const auto SiteAt=Location(Index);
 const auto P=SiteAt.at(DeliveryX,0.);
 return FVector(P.x,P.y,SiteAt.floor+YardLift(Index));
}
inline FVector Display(int32 Index,int32 Bay)
{
 const auto SiteAt=Location(Index);
 const auto P=SiteAt.at(StallX,Bay==0?-StallY:StallY);
 return FVector(P.x,P.y,SiteAt.floor+2.);
}
inline void Spawn(UWorld* World,int32 Index)
{
 if(!World || !Valid(Index))return;
 auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(!Cube)return;
 auto* Stable=World->SpawnActor<AActor>();
 if(!Stable)return;
 const auto Here=Location(Index);
 auto* Root=NewObject<USceneComponent>(Stable);
 Stable->AddInstanceComponent(Root);
 Stable->SetRootComponent(Root);
 Root->SetMobility(EComponentMobility::Static);
 Root->SetRelativeLocationAndRotation(FVector(Here.center.x,Here.center.y,Here.floor),FRotator(0.,Here.yaw,0.));
 Root->RegisterComponent();
 Stable->Tags.Add(TEXT("TownStable"));

 using Batch=UInstancedStaticMeshComponent;
 Batch* Pieces[Finishes]{};
 auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Oak.M_Raven_Oak"));
 auto* Shingles=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Terracotta1.M_Raven_Terracotta1"));
 auto* Footing=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_CastleStone.M_CastleStone"));
 const FLinearColor Palette[]={
  {.093f,.036f,.014f},{.34f,.19f,.075f},{.37f,.075f,.028f},{.28f,.25f,.21f},
  {.94f,.57f,.15f},{.014f,.073f,.066f},{.60f,.37f,.093f},{.19f,.076f,.026f}};
 static_assert(UE_ARRAY_COUNT(Palette)==Finishes);
 Build(Index,[&](const Part& Block)
 {
  auto*& Group=Pieces[Block.finish];
  if(!Group)
  {
   Group=NewObject<Batch>(Stable);
   Stable->AddInstanceComponent(Group);
   Group->SetupAttachment(Root);
   Group->SetMobility(EComponentMobility::Static);
   Group->SetStaticMesh(Cube);
   Group->SetCanEverAffectNavigation(false);
   Group->SetCollisionProfileName(Solid(Block.finish)?TEXT("BlockAll"):TEXT("NoCollision"));
   Group->SetCullDistances(21500,28500);
   Group->SetCastShadow(Solid(Block.finish));
   auto* Material=Block.finish==Oak?Wood:Block.finish==Tile?Shingles:Block.finish==Stone?Footing:nullptr;
   if(!Material && Basic)
    if(auto* Tint=UMaterialInstanceDynamic::Create(Basic,Stable))
    {
     Tint->SetVectorParameterValue(TEXT("Color"),Palette[Block.finish]);
     Material=Tint;
    }
   if(Material)Group->SetMaterial(0,Material);
  }
  Group->AddInstance(FTransform(FRotator(0.,0.,Block.roll),FVector(Block.x,Block.y,Block.z),
                                FVector(Block.dx,Block.dy,Block.dz)/100.),false);
 });
 for(auto* Group:Pieces)if(Group)Group->RegisterComponent();
 auto* Sign=NewObject<UTextRenderComponent>(Stable);
 Stable->AddInstanceComponent(Sign);
 Sign->SetupAttachment(Root);
 Sign->SetMobility(EComponentMobility::Static);
 Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Sign->SetRelativeLocation(FVector(268.,0.,280.));
 Sign->SetHorizontalAlignment(EHTA_Center);
 Sign->SetVerticalAlignment(EVRTA_TextCenter);
 Sign->SetText(FText::FromString(TEXT("HORSE STABLES")));
 Sign->SetWorldSize(36.f);
 Sign->SetTextRenderColor(FColor(255,227,163));
 Sign->SetCullDistance(10600.f);
 Sign->RegisterComponent();
 if(HasWagon(Index))
 {
  // The stable floor is raised above the yard. Keep both the visible
  // wheels and the blockers on the ground, relative to this same root.
  const FVector HitchSite(WagonX,WagonY,Frontier::TownZ-Here.floor);
  BlenderScenery::Spawn(Stable,Root,TEXT("CrownHall/StonebrookWagon.bin"),HitchSite,11000.f,BlenderScenery::Kind::Prop);
 }
 RidingHorse::Spawn(World,Display(Index,0),Yaw(Index));
}
}
