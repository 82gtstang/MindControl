#pragma once
#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "FleetPlan.h"
#include "CryptGameMode.h"
#include "Engine/World.h"

namespace FleetPlan
{
// Keep visual geometry out of collision cooking. The low-cost walkable
// deck follows the actor, including while the autopilot is moving a patrol.
inline void Fit(AStaticMeshActor* Ship,int32 Number)
{
 if(Number==Merchant)
  if(auto* Mode=Ship->GetWorld()->GetAuthGameMode<ACryptGameMode>())Mode->HarborTrader=Ship;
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
 // Keep moving blockers independent of the render mesh. A single convex
 // hull would close off the waist between the two raised castles.
 const auto Solid=[Ship](double X0,double X1,double Y,double HalfWidth,double Low,double High,double Yaw=0.)
 {
  auto* Part=NewObject<UBoxComponent>(Ship);
  Ship->AddInstanceComponent(Part);
  Part->SetupAttachment(Ship->GetRootComponent());
  Part->SetMobility(EComponentMobility::Movable);
  Part->InitBoxExtent(FVector((X1-X0)*.5,HalfWidth,(High-Low)*.5));
  Part->SetRelativeLocationAndRotation(FVector((X1+X0)*.5,Y,(High+Low)*.5),FRotator(0.,Yaw,0.));
  Part->SetCollisionProfileName(TEXT("BlockAll"));
  Part->SetGenerateOverlapEvents(false);
  Part->SetCanEverAffectNavigation(false);
  Part->RegisterComponent();
 };
 // The harbour trader already has a submerged hull in CryptSettlements.
 // The seagoing vessels need their own lower sections to move with them.
 for(const Beam& Span:Footing)
 {
  const double Draft=Span.halfWidth>=230.?84.:Span.halfWidth>=160.?51.:34.;
  Solid(Span.aft,Span.fore,0.,Span.halfWidth,Number==Merchant?Deck-38.:-Draft,Deck);
 }
 if(Number!=Merchant) Solid(-549.,488.,0.,133.,-158.,-82.);
 const double Aft=Stern(Number),Fore=Bow(Number);
 Solid(-930.,-523.,0.,226.,Deck-2.,Aft);
 Solid(542.,715.,0.,171.,Deck-2.,Fore);
 Solid(715.,889.,0.,122.,Deck-2.,Fore);
 const double MainX=Carrack(Number)?-50.:0.;
 Solid(MainX-23.,MainX+23.,0.,23.,Deck,1270.);
 if(Carrack(Number))
 {
  Solid(400.,440.,0.,20.,Deck,1040.);
  Solid(-838.,-804.,0.,17.,Aft,1160.);
 }
 // Leave both gun ports open. Match the taper of the forward parapet
 // and keep the full centre aisle clear around the tiller.
 const double SternRail=Aft+(Patrol(Number)?117.:103.);
 const double BowRail=Fore+(Patrol(Number)?117.:86.);
 // Match the starboard boarding opening in the rendered stern rail.
 Solid(-938.,-922.,(LadderLow-226.)*.5,(226.+LadderLow)*.5,Aft,SternRail);
 Solid(-938.,-922.,(LadderHigh+226.)*.5,(226.-LadderHigh)*.5,Aft,SternRail);
 Solid(881.,897.,0.,116.,Fore,BowRail);
 for(const double Side:{-1.,1.})
 {
  Solid(-523.,-243.,Side*265.,9.,Deck,253.);
  Solid(-127.,177.,Side*275.,9.,Deck,242.);
  Solid(293.,542.,Side*250.,9.,Deck,258.);
  Solid(-930.,-523.,Side*234.,8.,Aft,SternRail);
  Solid(534.,897.,Side*169.,8.,Fore,BowRail,-Side*16.99);
  for(const double Gun:NavalPlan::Stations)
   Solid(Gun-42.,Gun+42.,Side*191.,62.,Deck,231.);
 }
}
}
