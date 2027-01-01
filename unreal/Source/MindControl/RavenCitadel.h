#pragma once
#include "CoreMinimal.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RavenCitadelPlan.h"
#include "RavenKeepPlan.h"
#include "CrownHall.h"
#include "RavenPhotos.h"

namespace RavenCitadel
{
// Batch the entire addition in one actor. Rails and stairs always retain
// collision, including when their small decorative details are culled.
inline bool Spawn(UWorld* world,FVector centre,UMaterialInterface* stone,UMaterialInterface* paving)
{
 if(!world) return false;
 auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
 auto* basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!cube || !drum || !cone || !basic) return false;
 auto* fort=world->SpawnActor<AActor>();
 if(!fort) return false;
 auto* root=NewObject<USceneComponent>(fort);
 fort->AddInstanceComponent(root);
 fort->SetRootComponent(root);
 root->SetMobility(EComponentMobility::Static);
 root->SetRelativeLocation(centre);
 root->RegisterComponent();

 const auto paint=[&](FLinearColor tint)->UMaterialInterface*
 {
  auto* material=UMaterialInstanceDynamic::Create(basic,fort);
  if(!material) return basic;
  material->SetVectorParameterValue(TEXT("Color"),tint);
  return material;
 };
 auto* limestone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Limestone.M_Raven_Limestone"));
 if(!limestone) limestone=stone;
 using Group=UHierarchicalInstancedStaticMeshComponent;
 using F=Finish;
 Group* parts[static_cast<int32>(F::Count)]{};
 const auto batch=[&](F kind,UStaticMesh* shape,UMaterialInterface* finish,int32 distance,bool shadow)
 {
  auto* group=NewObject<Group>(fort);
  fort->AddInstanceComponent(group);
  group->SetupAttachment(root);
  group->SetMobility(EComponentMobility::Static);
  group->SetStaticMesh(shape);
  if(finish) group->SetMaterial(0,finish);
  group->SetCollisionProfileName(Solid(kind)?TEXT("BlockAll"):TEXT("NoCollision"));
  group->SetCanEverAffectNavigation(false);
  group->SetCastShadow(shadow);
  group->SetCullDistances(distance*4/5,distance);
  group->bAutoRebuildTreeOnInstanceChanges=false;
  if(kind==F::Ramp) group->SetHiddenInGame(true);
  parts[static_cast<int32>(kind)]=group;
 };
 // A finer, cooler stone course on the castle only. Older asset packs
 // retain the original stone until the new material is available.
 if(auto* ashlar=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_RavenAshlar.M_RavenAshlar")))
  stone=ashlar;
 auto* blue=paint(FLinearColor(.009f,.035f,.158f));
 auto* slate=paint(FLinearColor(.018f,.043f,.093f));
 batch(F::Stone,cube,stone,325000,true);
 // The upper platforms span the old district. Keep the streets lit and
 // avoid submitting those huge slabs to the mobile shadow cascades.
 batch(F::Paving,cube,paving?paving:stone,325000,false);
 batch(F::Drum,drum,limestone,325000,true);
 batch(F::Rail,cube,stone,232000,true);
 auto* oak=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Oak.M_Raven_Oak"));
 if(!oak) oak=paint(FLinearColor(.21f,.086f,.023f));
 batch(F::Oak,cube,oak,8000,true);
 batch(F::Timber,cube,oak,6500,false);
 batch(F::Leather,cube,paint(FLinearColor(.35f,.051f,.021f)),5000,false);
 batch(F::Linen,cube,paint(FLinearColor(.73f,.60f,.40f)),7500,false);
 batch(F::Ramp,cube,stone,18000,false);
 batch(F::Trim,cube,limestone,226000,false);
 batch(F::Tread,cube,limestone,18000,false);
 batch(F::Ring,drum,stone,188000,false);
 batch(F::Slate,cone,slate,325000,true);
 batch(F::Cloth,cube,blue,246000,false);
 batch(F::Gold,cube,paint(FLinearColor(.86f,.47f,.092f)),179000,false);
 const auto add=[&](const Part& p)
 {
  auto* group=parts[static_cast<int32>(p.kind)];
  group->AddInstance(FTransform(FRotator(p.pitch,p.yaw,0.),FVector(p.x,p.y,p.z),FVector(p.dx,p.dy,p.dz)/100.),false);
 };
 // Stairs-only rooms 03-06 lie between the entrance and lower keep.
 // Offsets come from the gameplay plan, so fast travel and climbing agree.
 unsigned roomMask=0,ascentMask=0,galleryMask=0;
 bool furnishedCourt=false;
 for(int32 level=1;level<=15;++level)
 {
  const double baseZ=level<=2?LiftStops[level-1].z:
                     level<=6?(level-2)*RavenKeep::Storey:LiftStops[level-5].z;
  const FString assetPath=FString::Printf(TEXT("CrownHall/Floor%02d.bin"),level);
  const float range=level==13?38000.f:level>=12?12500.f:level>=7?15600.f:9200.f;
  if(!BlenderScenery::Spawn(fort,root,*assetPath,FVector(0.,0.,baseZ),range,BlenderScenery::Kind::Interior))
   continue;
  BlenderScenery::SpawnTextured(fort,root,level,FVector(0.,0.,baseZ),range);
  if(level>=2 && level<=6)roomMask|=1u<<(level-2);
  if(level>=7 && level<=11)galleryMask|=1u<<(level-7);
  if(level==12)furnishedCourt=true;
  if(level>=13)ascentMask|=1u<<(level-13);
 }
 Build(add,ascentMask,furnishedCourt,galleryMask);
 RavenKeep::Build(add,true,roomMask);
 CrownHall::Spawn(fort,root);
 for(auto* group:parts)
 {
  group->bAutoRebuildTreeOnInstanceChanges=true;
  group->RegisterComponent();
  group->BuildTreeIfOutdated(true,true);
 }
 RavenPhotos::Start(world,centre);
 return true;
}
}
