#pragma once
#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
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

// M_CrownHall uses metres on both procedural cave walls and RH01 meshes.
// Keep V vertical on walls and project relief onto the actual shaded face.
// The handedness changes across opposite faces with the same projection.
inline void FinishFrame(const FVector& point,const FVector& normal,uint8 axis,
                        FVector2D& uv,FProcMeshTangent& tangent)
{
 const FVector u=axis==0?FVector::RightVector:FVector::ForwardVector;
 const FVector v=axis==2?FVector::RightVector:FVector::UpVector;
 FVector x=FVector::CrossProduct(v,normal);
 if(FVector::DotProduct(x,u)<0.) x=-x;
 if(!x.Normalize()) x=(u-normal*FVector::DotProduct(normal,u)).GetSafeNormal();
 const bool flip=FVector::DotProduct(FVector::CrossProduct(normal,x),v)<0.;
 tangent=FProcMeshTangent(x,flip);
 uv=FVector2D((axis==0?point.Y:point.X)*.01,(axis==2?point.Y:point.Z)*.01);
}

inline uint8 FinishAxis(const FVector& face)
{
 const double a=FMath::Abs(face.X),b=FMath::Abs(face.Y),c=FMath::Abs(face.Z);
 const double eps=.0001*face.Size();
 if(c+eps>=FMath::Max(a,b)) return 2;
 return a+eps>=b?0:1;
}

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
 {
  // The exporter splits vertices at projection boundaries. Find connected
  // charts before choosing an axis, since quantized 45-degree faces may
  // otherwise disagree when two runs of triangles meet at the far edge.
  TArray<int32> links;
  links.Init(-1,count);
  const auto rootIndex=[&links](int32 i)
  {
   while(links[i]>=0)
   {
    if(links[links[i]]>=0) links[i]=links[links[i]];
    i=links[i];
   }
   return i;
  };
  const auto merge=[&links,&rootIndex](int32 a,int32 b)
  {
   a=rootIndex(a);
   b=rootIndex(b);
   if(a==b)return;
   if(links[b]<links[a])Swap(a,b);
   links[a]+=links[b];
   links[b]=a;
  };
  for(int32 i=0;i<indices.Num();i+=3)
  {
   merge(indices[i],indices[i+1]);
   merge(indices[i],indices[i+2]);
  }
  TArray<uint8> planes;
  planes.Init(3,count);
  TArray<float> weights;
  weights.Init(0.f,count);
  for(int32 i=0;i<indices.Num();i+=3)
  {
   const int32 a=indices[i],b=indices[i+1],c=indices[i+2];
   const int32 chart=rootIndex(a);
   const FVector face=FVector::CrossProduct(positions[b]-positions[a],positions[c]-positions[a]);
   const float area=static_cast<float>(face.SizeSquared());
   if(area>weights[chart])
   {
    planes[chart]=FinishAxis(face);
    weights[chart]=area;
   }
  }
  weights.Empty();
  for(int32 i=0;i<count;++i)
  {
   const int32 chart=rootIndex(i);
   FVector2D uv;
   FProcMeshTangent tangent;
   FinishFrame(positions[i],normals[i],planes[chart],uv,tangent);
   // The shader repeats every 12 m. Preserve sub-centimetre detail on
   // small props hundreds of metres from the lift, even with half UVs.
   const FVector& pivot=positions[chart];
   uv.X-=12.*FMath::RoundToDouble((planes[chart]==0?pivot.Y:pivot.X)/1200.);
   uv.Y-=12.*FMath::RoundToDouble((planes[chart]==2?pivot.Y:pivot.Z)/1200.);
   uvs.Add(uv);
   tangents.Add(tangent);
  }
 }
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

// RT01 holds the reviewed castle props of one floor. Colour comes from a
// 4096 atlas, vertex RGB is the light baked around the prop and alpha is the
// same finish code as RH01. Collision stays in the matching RH01 file.
struct SkinVertex { float x,y,z,nx,ny,nz,u,v; uint8 r,g,b,kind; };
static_assert(sizeof(SkinVertex)==36);

inline bool SpawnTextured(AActor* owner,USceneComponent* root,int32 level,const FVector& offset,float cullDistance)
{
 if(!owner || !root) return false;
 const FString path=FPaths::ProjectContentDir()/FString::Printf(TEXT("CrownHall/Props%02d.bin"),level);
 const auto fail=[level](const TCHAR* reason)
 {
  UE_LOG(LogTemp,Warning,TEXT("Skipping scenery Props%02d: %s"),level,reason);
  return false;
 };
 TUniquePtr<FArchive> source(IFileManager::Get().CreateFileReader(*path));
 if(!source || source->TotalSize()<16) return fail(TEXT("missing textured props"));
 Header h{};
 source->Serialize(&h,sizeof(h));
 if(source->IsError() || FMemory::Memcmp(h.magic,"RT01",4)!=0 || h.vertices<3 || h.vertices>1000000 ||
    !h.triangles || h.triangles>2000000 || h.boxes ||
    source->TotalSize()!=16+36LL*h.vertices+12LL*h.triangles) return fail(TEXT("invalid RT01 file"));
 auto* base=LoadObject<UMaterialInterface>(nullptr,
  TEXT("/Game/Environment/MindControl/Medieval/M_RavenProps.M_RavenProps"));
 const FString atlasPath=FString::Printf(
  TEXT("/Game/Environment/MindControl/Medieval/T_RavenProps%02d.T_RavenProps%02d"),level,level);
 auto* atlas=LoadObject<UTexture2D>(nullptr,*atlasPath);
 if(!base || !atlas) return fail(TEXT("missing prop material or atlas"));
 const int32 count=static_cast<int32>(h.vertices);
 TArray<FVector> positions,normals;
 TArray<FVector2D> tile,detail;
 TArray<FLinearColor> colors;
 positions.Reserve(count);
 normals.Reserve(count);
 tile.Reserve(count);
 detail.Reserve(count);
 colors.Reserve(count);
 TArray<SkinVertex> chunk;
 chunk.SetNumUninitialized(FMath::Min(count,4096));
 while(positions.Num()<count)
 {
  const int32 n=FMath::Min(count-positions.Num(),chunk.Num());
  source->Serialize(chunk.GetData(),int64(n)*36);
  if(source->IsError()) return fail(TEXT("unreadable vertices"));
  for(int32 i=0;i<n;++i)
  {
   const auto& v=chunk[i];
   const FVector point(v.x,v.y,v.z),normal(v.nx,v.ny,v.nz);
   if(point.ContainsNaN() || point.GetAbsMax()>100000. || normal.ContainsNaN() ||
      !FMath::IsNearlyEqual(normal.SizeSquared(),1.,.01) ||
      !(v.u>=0.f && v.u<=1.f && v.v>=0.f && v.v<=1.f)) return fail(TEXT("invalid vertex"));
   positions.Add(point);
   normals.Add(normal);
   // Procedural meshes store half-float UVs, which would round to whole
   // texels here. A coarse exact step plus a small remainder stays sharp.
   const FVector2D coarse(FMath::RoundToDouble(v.u*64.)/64.,FMath::RoundToDouble(v.v*64.)/64.);
   tile.Add(coarse);
   detail.Add(FVector2D(v.u,v.v)-coarse);
   colors.Add(FLinearColor::FromSRGBColor(FColor(v.r,v.g,v.b,v.kind)));
  }
 }
 TArray<int32> indices;
 indices.SetNumUninitialized(static_cast<int32>(h.triangles)*3);
 source->Serialize(indices.GetData(),int64(indices.Num())*4);
 if(source->IsError()) return fail(TEXT("unreadable triangle list"));
 for(const int32 index:indices)
  if(index<0 || index>=count) return fail(TEXT("invalid triangle index"));
 source.Reset();
 auto* skin=UMaterialInstanceDynamic::Create(base,owner);
 if(!skin) return fail(TEXT("could not create the prop material"));
 skin->SetTextureParameterValue(TEXT("Atlas"),atlas);
 auto* mesh=NewObject<UProceduralMeshComponent>(owner);
 owner->AddInstanceComponent(mesh);
 mesh->SetupAttachment(root);
 mesh->SetMobility(EComponentMobility::Static);
 mesh->SetRelativeLocation(offset);
 mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 mesh->SetGenerateOverlapEvents(false);
 mesh->SetCanEverAffectNavigation(false);
 mesh->SetCastShadow(false);
 mesh->SetCullDistance(cullDistance);
 mesh->SetMaterial(0,skin);
 mesh->CreateMeshSection_LinearColor(0,positions,indices,normals,tile,detail,{},{},colors,{},false,false);
 mesh->RegisterComponent();
 UE_LOG(LogTemp,Display,TEXT("RavenPhotos: textured props %02d, %d vertices"),level,count);
 return true;
}
}
