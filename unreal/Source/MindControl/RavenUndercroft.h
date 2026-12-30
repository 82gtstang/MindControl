#pragma once
#include "CoreMinimal.h"
#include "RavenPrisonPlan.h"
#include "RavenCavePlan.h"
#include "RavenKarst.h"
#include "BlenderScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace RavenUnder
{
// Submit one locally culled visual mesh per sector. Restrict UV positions
// to the local neighbourhood for phones using half-precision coordinates.
inline void Dress(AActor* actor,USceneComponent* root,const TArray<Part>& layout,
                  UMaterialInterface* material)
{
 using namespace RavenKarst;
 TArray<FVector> positions,normals;
 TArray<FProcMeshTangent> tangents;
 TArray<FVector2D> uvs;
 TArray<FLinearColor> colors;
 TArray<int32> indices;
 constexpr double length=3600.;
 for(int32 cell=0;cell<RavenKarst::Cells;++cell)
 {
  positions.Reset();normals.Reset();tangents.Reset();uvs.Reset();colors.Reset();indices.Reset();
  const double y=RavenKarst::AnchorY(cell);
  const FVector anchor(cell==0?0.:1200.*std::round(RavenCave::CenterX(y)/1200.),y,0.);
  // Bake the existing torch and mineral positions into nearby vertices. No
  // movable point light needs to be submitted for each crystal on mobile.
  struct Bounce {FVector source; FLinearColor energy;};
  TArray<Bounce> lights;
  for(const auto& item:layout)
  {
   const bool torch=item.kind==Finish::Flame;
   if(!torch && item.kind!=Finish::Crystal)continue;
   if(FMath::Abs(item.y-y)>length*.5+1210.)continue;
   const FLinearColor tint=torch?FLinearColor(1.95f,.67f,.12f):FLinearColor(.12f,.72f,1.15f);
   const float intensity=FMath::Clamp(float(item.dz/(torch?28.:116.)),.12f,1.1f);
   lights.Add(Bounce{FVector(item.x,item.y,item.z),tint*intensity});
  }
  const auto append=[&](Pt a,Pt b,Pt c,Tint tint)
  {
   const FVector p(a.x,a.y,a.z),q(b.x,b.y,b.z),r(c.x,c.y,c.z);
   const FVector face=FVector::CrossProduct(q-p,r-p);
   const FVector normal=face.GetSafeNormal();
   if(normal.IsNearlyZero())return;
   const uint8 plane=BlenderScenery::FinishAxis(face);
   const int32 index=positions.Num();
   const bool glow=tint.finish==122 || tint.finish==255;
   const uint8 layer=(tint.finish==8 || tint.finish==24)?uint8(tint.finish+1):tint.finish;
   const FLinearColor albedo=FLinearColor::FromSRGBColor(FColor(tint.r,tint.g,tint.b,layer));
   for(const FVector& point:{p,q,r})
   {
    FVector2D uv;
    FProcMeshTangent tangent;
    BlenderScenery::FinishFrame(point-anchor,normal,plane,uv,tangent);
    FLinearColor color=albedo;
    if(!glow)
    {
     FLinearColor incident(.74f,.78f,.85f);
     for(const auto& light:lights)
     {
      const FVector ray=light.source-point;
      const double d2=ray.SizeSquared();
      if(d2>640000.)continue;
      const double slope=FVector::DotProduct(ray,normal)/std::sqrt(d2+25.);
      const float weight=float((.28+.72*std::max(0.,slope))*(1.-d2/640000.)/(1.+d2/43100.));
      incident+=light.energy*weight;
     }
     color=albedo*incident;
     color.A=albedo.A;
    }
    positions.Add(point-anchor);normals.Add(normal);colors.Add(color);
    tangents.Add(tangent);uvs.Add(uv);
   }
   // ProceduralMesh uses clockwise front faces. The geometry generator
   // exports conventional outward cross products, including on the vault.
   indices.Add(index);indices.Add(index+2);indices.Add(index+1);
  };
  for(const auto& item:layout)
   if(RavenKarst::Cell(item.y)==cell)RavenKarst::Build(item,append);
  if(indices.Num()==0)continue;
  auto* mesh=NewObject<UProceduralMeshComponent>(actor);
  actor->AddInstanceComponent(mesh);
  mesh->SetupAttachment(root);
  mesh->SetMobility(EComponentMobility::Static);
  mesh->SetRelativeLocation(anchor);
  mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  mesh->SetGenerateOverlapEvents(false);
  mesh->SetCanEverAffectNavigation(false);
  mesh->SetCastShadow(false);
  mesh->SetCullDistance(14800.f);
  mesh->SetMaterial(0,material);
  mesh->CreateMeshSection_LinearColor(0,positions,indices,normals,uvs,{},{},{},colors,tangents,false,false);
  mesh->RegisterComponent();
 }
}

// The gameplay code moves these two groups independently. Neither the iron
// grille nor the secret door is baked into the surrounding static geometry.
inline void Spawn(UWorld* world,FVector origin,UMaterialInterface* stone,UMaterialInterface* paving,
 TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>& gate,
 TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>& seal)
{
 auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!world || !cube || !base)return;
 auto* actor=world->SpawnActor<AActor>();
 if(!actor)return;
 auto* root=NewObject<USceneComponent>(actor);
 actor->AddInstanceComponent(root);
 actor->SetRootComponent(root);
 root->SetMobility(EComponentMobility::Static);
 root->SetRelativeLocation(origin);
 root->RegisterComponent();
 auto* finish=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/Medieval/M_CrownHall.M_CrownHall"));
 auto* sealFace=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/M_RavenAshlar.M_RavenAshlar"));
 auto* iron=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/M_RavenGateIron.M_RavenGateIron"));
 if(!iron)
 {
  auto* fallback=UMaterialInstanceDynamic::Create(base,actor);
  if(fallback)fallback->SetVectorParameterValue(TEXT("Color"),FLinearColor(.065f,.059f,.053f));
  iron=fallback;
 }
 using H=UHierarchicalInstancedStaticMeshComponent;
 using F=Finish;
 const auto batch=[&](bool moving,UMaterialInterface* material)
 {
  auto* mesh=NewObject<H>(actor);
  actor->AddInstanceComponent(mesh);
  mesh->SetupAttachment(root);
  mesh->SetMobility(moving?EComponentMobility::Movable:EComponentMobility::Static);
  mesh->SetStaticMesh(cube);
  mesh->SetMaterial(0,material?material:base);
  mesh->SetCollisionProfileName(TEXT("BlockAll"));
  mesh->SetGenerateOverlapEvents(false);
  mesh->SetCanEverAffectNavigation(false);
  mesh->SetCastShadow(false);
  mesh->SetCullDistances(9100,11600);
  mesh->SetHiddenInGame(!moving);
  mesh->bAutoRebuildTreeOnInstanceChanges=false;
  return mesh;
 };
 auto* barriers=batch(false,stone);
 auto* grille=batch(true,iron);
 auto* secret=batch(true,sealFace?sealFace:stone);
 TArray<Part> layout;
 const auto emit=[&](const Part& item)
 {
  if(item.kind!=F::Gate && item.kind!=F::Seal && item.kind!=F::Ramp)layout.Add(item);
  if(!Solid(item.kind))return;
  auto* mesh=item.kind==F::Gate?grille:item.kind==F::Seal?secret:barriers;
  const FRotator angle(item.pitch,item.yaw,item.roll);
  const FVector at(item.x,item.y,item.z);
  // Restrict collision to the inner part of each fractured profile. The
  // existing continuous wall and walkable slabs still seal the edges.
  FVector size(item.dx,item.dy,item.dz);
  if(item.kind==F::Rock)size*=.82;
  mesh->AddInstance(FTransform(angle,at,size*.01),false);
 };
 RavenPrison::Build(emit);
 RavenCave::Build(emit);
 Dress(actor,root,layout,finish?finish:(stone?stone:(paving?paving:base)));
 for(auto* mesh:{barriers,grille,secret})
 {
  mesh->bAutoRebuildTreeOnInstanceChanges=true;
  mesh->RegisterComponent();
  mesh->BuildTreeIfOutdated(true,true);
 }
 gate=grille;
 seal=secret;
}
}
