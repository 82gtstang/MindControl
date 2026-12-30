#pragma once
#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/Archive.h"

namespace BlenderScenery
{
// RH01 is little-endian on both the editor and Android. Positions and full
// box sizes are centimetres relative to the local scene anchor.
enum class Kind { Building, Prop, Interior };
struct Header { uint8 magic[4]; uint32 vertices,triangles,boxes; };
struct Vertex { float x,y,z,nx,ny,nz; uint8 r,g,b,kind; };
struct CollisionBox { float x,y,z,dx,dy,dz,pitch; };
static_assert(sizeof(Header)==16 && sizeof(Vertex)==28 && sizeof(CollisionBox)==28);

inline bool Spawn(AActor* owner,USceneComponent* root,const TCHAR* asset,const FVector& offset,
                  float cullDistance,Kind kind)
{
 if(!owner || !root) return false;
 const auto fail=[asset](const TCHAR* reason)
 {
  UE_LOG(LogTemp,Warning,TEXT("Skipping scenery %s: %s"),asset,reason);
  return false;
 };
 const FString path=FPaths::ProjectContentDir()/asset;
 TUniquePtr<FArchive> source(IFileManager::Get().CreateFileReader(*path));
 if(!source || source->TotalSize()<16) return fail(TEXT("missing or truncated geometry"));
 Header h{};
 source->Serialize(&h,sizeof(h));
 if(source->IsError() || FMemory::Memcmp(h.magic,"RH01",4)!=0 ||
    h.vertices<3 || h.vertices>1000000 || !h.triangles || h.triangles>2000000 ||
    !h.boxes || h.boxes>4096) return fail(TEXT("invalid RH01 header"));
 const int64 expected=16+28LL*h.vertices+12LL*h.triangles+28LL*h.boxes;
 if(source->TotalSize()!=expected) return fail(TEXT("incorrect binary size"));

 auto* finish=LoadObject<UMaterialInterface>(nullptr,
  TEXT("/Game/Environment/MindControl/Medieval/M_CrownHall.M_CrownHall"));
 if(!finish) return fail(TEXT("missing M_CrownHall material"));
 TArray<FVector> positions,normals;
 TArray<FProcMeshTangent> tangents;
 TArray<FVector2D> uvs;
 TArray<FLinearColor> colors;
 const int32 count=static_cast<int32>(h.vertices);
 positions.Reserve(count);
 normals.Reserve(count);
 tangents.Reserve(count);
 uvs.Reserve(count);
 colors.Reserve(count);
 // Stream vertices in blocks so a second copy of the entire file never
 // needs to coexist with the mesh arrays on a phone.
 TArray<Vertex> chunk;
 chunk.SetNumUninitialized(FMath::Min(count,4096));
 while(positions.Num()<count)
 {
  const int32 n=FMath::Min(count-positions.Num(),chunk.Num());
  source->Serialize(chunk.GetData(),int64(n)*28);
  if(source->IsError()) return fail(TEXT("unreadable vertices"));
  for(int32 i=0;i<n;++i)
  {
   const auto& v=chunk[i];
   const FVector point(v.x,v.y,v.z),normal(v.nx,v.ny,v.nz);
   if(point.ContainsNaN() || point.GetAbsMax()>100000. || normal.ContainsNaN() ||
      !FMath::IsNearlyEqual(normal.SizeSquared(),1.,.01))
    return fail(TEXT("invalid vertex or normal"));
   positions.Add(point);
   normals.Add(normal);
   const FVector axis=FMath::Abs(normal.Z)>.91?FVector::RightVector:FVector::UpVector;
   tangents.Emplace(FVector::CrossProduct(axis,normal).GetSafeNormal(),false);
   // Dominant-axis UVs give both floors and vertical stonework a grain.
   if(FMath::Abs(normal.Z)>.67) uvs.Emplace(point.X/210.,point.Y/210.);
   else uvs.Emplace((FMath::Abs(normal.X)>FMath::Abs(normal.Y)?point.Y:point.X)/210.,point.Z/210.);
   // VertexColor expects linear RGB. Alpha selects the surface treatment.
   colors.Add(FLinearColor::FromSRGBColor(FColor(v.r,v.g,v.b,v.kind)));
  }
 }
 TArray<int32> indices;
 indices.SetNumUninitialized(static_cast<int32>(h.triangles)*3);
 source->Serialize(indices.GetData(),int64(indices.Num())*4);
 if(source->IsError()) return fail(TEXT("unreadable triangle list"));
 for(const int32 index:indices)
  if(index<0 || index>=count) return fail(TEXT("invalid triangle index"));
 TArray<CollisionBox> boxes;
 boxes.SetNumUninitialized(static_cast<int32>(h.boxes));
 source->Serialize(boxes.GetData(),int64(boxes.Num())*28);
 if(source->IsError()) return fail(TEXT("unreadable collision boxes"));
 source.Reset();
 for(const auto& b:boxes)
 {
  const FVector center(b.x,b.y,b.z),size(b.dx,b.dy,b.dz);
  if(center.ContainsNaN() || center.GetAbsMax()>100000. || size.ContainsNaN() ||
     size.GetMin()<=0. || size.GetMax()>100000. || !FMath::IsFinite(b.pitch))
   return fail(TEXT("invalid collision box"));
 }

 // Validate all geometry before attaching anything. One visual section,
 // with separate simple collision that stays active beyond the draw range.
 auto* mesh=NewObject<UProceduralMeshComponent>(owner);
 owner->AddInstanceComponent(mesh);
 mesh->SetupAttachment(root);
 mesh->SetMobility(EComponentMobility::Static);
 mesh->SetRelativeLocation(offset);
 mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 mesh->SetGenerateOverlapEvents(false);
 mesh->SetCanEverAffectNavigation(false);
 mesh->SetCastShadow(kind==Kind::Prop);
 mesh->SetCullDistance(cullDistance);
 mesh->SetMaterial(0,finish);
 mesh->CreateMeshSection_LinearColor(0,positions,indices,normals,uvs,{},{},{},colors,tangents,false,false);
 mesh->RegisterComponent();
 if(kind==Kind::Interior)
 {
  if(auto* unit=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")))
  {
   auto* shapes=NewObject<UInstancedStaticMeshComponent>(owner);
   owner->AddInstanceComponent(shapes);
   shapes->SetupAttachment(root);
   shapes->SetRelativeLocation(offset);
   shapes->SetMobility(EComponentMobility::Static);
   shapes->SetStaticMesh(unit);
   shapes->SetCollisionProfileName(TEXT("BlockAll"));
   shapes->SetGenerateOverlapEvents(false);
   shapes->SetCanEverAffectNavigation(false);
   shapes->SetCastShadow(false);
   shapes->SetHiddenInGame(true);
   for(const auto& b:boxes)
    shapes->AddInstance(FTransform(FRotator(b.pitch,0.,0.),FVector(b.x,b.y,b.z),
                                    FVector(b.dx,b.dy,b.dz)/100.),false);
   shapes->RegisterComponent();
   return true;
  }
 }
 for(const auto& b:boxes)
 {
  auto* wall=NewObject<UBoxComponent>(owner);
  owner->AddInstanceComponent(wall);
  wall->SetupAttachment(root);
  wall->SetMobility(EComponentMobility::Static);
  wall->SetRelativeLocationAndRotation(offset+FVector(b.x,b.y,b.z),FRotator(b.pitch,0.,0.));
  wall->InitBoxExtent(FVector(b.dx,b.dy,b.dz)*.5);
  wall->SetCollisionProfileName(TEXT("BlockAll"));
  if(kind==Kind::Prop)wall->CanCharacterStepUpOn=ECB_No;
  wall->SetGenerateOverlapEvents(false);
  wall->SetCanEverAffectNavigation(false);
  wall->SetHiddenInGame(true);
  wall->RegisterComponent();
 }
 return true;
}
}
