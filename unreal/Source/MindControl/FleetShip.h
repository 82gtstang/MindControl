#pragma once
#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "FleetPlan.h"

namespace FleetPlan
{
// Keep visual geometry out of collision cooking. The low-cost walkable
// deck follows the actor, including while the autopilot is moving a patrol.
inline void Fit(AStaticMeshActor* Ship,int32 Number)
{
 auto* Surface=NewObject<UProceduralMeshComponent>(Ship);
 Ship->AddInstanceComponent(Surface);
 Surface->SetupAttachment(Ship->GetRootComponent());
 Surface->SetMobility(EComponentMobility::Movable);
 Surface->SetCollisionProfileName(TEXT("NoCollision"));
 Surface->SetCanEverAffectNavigation(false);
 Surface->SetCullDistance(108000.f);
 TArray<FVector> Vertices,Normals;
 TArray<FVector2D> UV;
 TArray<FLinearColor> Colors;
 TArray<int32> Indices;
 TArray<FProcMeshTangent> Tangents;
 TMap<FIntVector,FVector> Seams;
 const auto Key=[](FVector P)
 {
  return FIntVector(FMath::RoundToInt(P.X*100.),FMath::RoundToInt(P.Y*100.),FMath::RoundToInt(P.Z*100.));
 };
 const auto AddFace=[&](V A,V B,V C,V D,V Color,Finish Style)
 {
  const V Normal=(B-A).cross(C-A).unit();
  const bool Triangle=(C-D).squared()==0.;
  const int32 First=Vertices.Num();
  // Unreal's front-facing triangles wind clockwise.
  Indices.Append({First,First+2,First+1});
  if(!Triangle) Indices.Append({First,First+3,First+2});
  const V Corner[]={A,B,C,D};
  for(int32 I=0;I<(Triangle?3:4);++I)
  {
   const V P=Corner[I];
   Vertices.Emplace(P.x,P.y,P.z);
   Normals.Emplace(Normal.x,Normal.y,Normal.z);
   if(Style==Cloth)
   {
    const FIntVector Stitch=Key(Vertices.Last());
    if(auto* Sum=Seams.Find(Stitch)) *Sum+=Normals.Last();
    else Seams.Add(Stitch,Normals.Last());
   }
   const double U=std::abs(Normal.x)>.72?P.y:P.x;
   const double R=std::abs(Normal.z)>.72?P.y:P.z;
   UV.Emplace(U*.0025,R*.01);
   Colors.Emplace(float(Color.x),float(Color.y),float(Color.z),float(Style)/3.f);
  }
 };
 Build(Number,AddFace);
 // Keep the hard edges of timber and spars, but blend the sail normals
 // across separate coloured panels so they read as a single curved surface.
 Tangents.Reserve(Vertices.Num());
 for(int32 I=0;I<Vertices.Num();++I)
 {
  FVector& N=Normals[I];
  if(Colors[I].A==float(Cloth)/3.f)
  {
   const FVector Smooth=Seams.FindChecked(Key(Vertices[I])).GetSafeNormal();
   if(!Smooth.IsNearlyZero()) N=Smooth;
  }
  const FVector Axis=FMath::Abs(N.Z)>.9?FVector::RightVector:FVector::UpVector;
  Tangents.Emplace(FVector::CrossProduct(Axis,N).GetSafeNormal(),false);
 }
 Surface->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UV,Colors,Tangents,false);
 auto* Livery=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_FleetLivery.M_FleetLivery"));
 if(Livery) Surface->SetMaterial(0,Livery);
 Surface->RegisterComponent();
 for(const Beam& Span:Footing)
 {
  auto* Base=NewObject<UBoxComponent>(Ship);
  Ship->AddInstanceComponent(Base);
  Base->SetupAttachment(Ship->GetRootComponent());
  Base->SetMobility(EComponentMobility::Movable);
  Base->InitBoxExtent(FVector((Span.fore-Span.aft)*.5,Span.halfWidth,19.));
  Base->SetRelativeLocation(FVector((Span.fore+Span.aft)*.5,0,Deck-19.));
  Base->SetCollisionProfileName(TEXT("BlockAll"));
  Base->SetCanEverAffectNavigation(false);
  Base->RegisterComponent();
 }
}
}
