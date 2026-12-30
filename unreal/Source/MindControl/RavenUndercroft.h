#pragma once
#include "CoreMinimal.h"
#include "RavenPrisonPlan.h"
#include "RavenCavePlan.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace RavenUnder
{
// Only the iron grille and the loose stone change during play. Each is
// its own group, so both the visible pieces and collision change together.
inline void Spawn(UWorld* world,FVector origin,UMaterialInterface* stone,UMaterialInterface* paving,
 TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>& gate,
 TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>& seal)
{
 auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 auto* base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!world || !cube || !base) return;
 auto* actor=world->SpawnActor<AActor>();
 if(!actor) return;
 auto* root=NewObject<USceneComponent>(actor);
 actor->AddInstanceComponent(root);
 actor->SetRootComponent(root);
 root->SetMobility(EComponentMobility::Static);
 root->SetRelativeLocation(origin);
 root->RegisterComponent();
 const auto paint=[&](FLinearColor tint)->UMaterialInterface*
 {
  auto* material=UMaterialInstanceDynamic::Create(base,actor);
  if(!material) return base;
  material->SetVectorParameterValue(TEXT("Color"),tint);
  return material;
 };
 using H=UHierarchicalInstancedStaticMeshComponent;
 using F=Finish;
 H* parts[static_cast<int32>(F::Count)]{};
 const auto batch=[&](F kind,UMaterialInterface* material)
 {
  auto* mesh=NewObject<H>(actor);
  actor->AddInstanceComponent(mesh);
  mesh->SetupAttachment(root);
  mesh->SetMobility(kind==F::Gate || kind==F::Seal?EComponentMobility::Movable:EComponentMobility::Static);
  mesh->SetStaticMesh(sphere && (kind==F::Rock || kind==F::Boulder)?sphere:cube);
  mesh->SetMaterial(0,material?material:base);
  mesh->SetCollisionProfileName(Solid(kind)?TEXT("BlockAll"):TEXT("NoCollision"));
  mesh->SetCanEverAffectNavigation(false);
  mesh->SetCastShadow(false);
  mesh->SetCullDistances(9100,11600);
  mesh->bAutoRebuildTreeOnInstanceChanges=false;
  if(kind==F::Ramp) mesh->SetHiddenInGame(true);
  parts[static_cast<int32>(kind)]=mesh;
 };
 auto* iron=paint(FLinearColor(.047f,.056f,.071f));
 auto* oak=paint(FLinearColor(.21f,.083f,.03f));
 auto* rock=paint(FLinearColor(.145f,.18f,.21f));
 batch(F::Stone,stone);
 batch(F::Paving,paving?paving:stone);
 batch(F::Iron,iron);
 batch(F::Wood,oak);
 batch(F::Rock,rock);
 batch(F::Ramp,stone);
 batch(F::Trim,paint(FLinearColor(.38f,.348f,.28f)));
 batch(F::Bars,iron);
 batch(F::Plank,oak);
 batch(F::Tread,paving);
 batch(F::Boulder,rock);
 batch(F::Crystal,paint(FLinearColor(.065f,1.55f,2.9f)));
 batch(F::Flame,paint(FLinearColor(4.f,1.33f,.089f)));
 batch(F::Gate,iron);
 batch(F::Seal,paint(FLinearColor(.68f,.385f,.139f)));
 const auto emit=[&](const Part& item)
 {
  auto* mesh=parts[static_cast<int32>(item.kind)];
  const FRotator angle(item.pitch,item.yaw,item.roll);
  mesh->AddInstance(FTransform(angle,FVector(item.x,item.y,item.z),FVector(item.dx,item.dy,item.dz)*.01),false);
 };
 RavenPrison::Build(emit);
 RavenCave::Build(emit);
 for(auto* mesh:parts)
 {
  mesh->bAutoRebuildTreeOnInstanceChanges=true;
  mesh->RegisterComponent();
  mesh->BuildTreeIfOutdated(true,true);
 }
 gate=parts[static_cast<int32>(F::Gate)];
 seal=parts[static_cast<int32>(F::Seal)];
}
}
