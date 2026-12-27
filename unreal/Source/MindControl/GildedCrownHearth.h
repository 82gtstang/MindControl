#pragma once

#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

namespace GildedCrownHearth
{
 inline void Spawn(AActor* Owner, USceneComponent* Root, const FVector& Pub)
 {
  auto* Material = LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/GildedCrown/Runtime/M_CrownHearth.M_CrownHearth"));
  if (Material)
  {
   // Two shallow, bowed sheets nest between the grate (1121) and back wall
   // (1219). Both use one draw call. UV.x selects the layer and local width.
   auto* Fire = NewObject<UProceduralMeshComponent>(Owner);
   Owner->AddInstanceComponent(Fire);
   Fire->SetupAttachment(Root);
   Fire->SetRelativeLocation(Pub + FVector(0,0,12)); // hall floor datum
   Fire->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Fire->SetCanEverAffectNavigation(false);
   Fire->SetCastShadow(false);
   TArray<FVector> Vertices;
   TArray<int32> Indices;
   TArray<FVector2D> UV;
   constexpr int32 Segments = 8;
   for (int32 Layer = 0; Layer < 2; ++Layer)
   {
    for (int32 I = 0; I <= Segments; ++I)
    {
     const double U = double(I)/Segments;
     const double X = U*2.-1.;
     const double Depth = Layer ? 1135.+12.*X*X : 1173.-14.*X*X;
     const int32 Base = Vertices.Num();
     Vertices.Emplace(97.*X,Depth,24.);
     Vertices.Emplace(97.*X,Depth+10.,Layer ? 139. : 178.);
     UV.Emplace(U+2.*Layer,1.);
     UV.Emplace(U+2.*Layer,0.);
     if (I < Segments)
      Indices.Append({Base,Base+2,Base+1,Base+1,Base+2,Base+3});
    }
   }
   Fire->CreateMeshSection_LinearColor(0,Vertices,Indices,{},UV,{},{},false);
   Fire->SetMaterial(0,Material);
   Fire->RegisterComponent();
  }
  else
  {
   UE_LOG(LogTemp,Error,TEXT("Missing Gilded Crown hearth material"));
  }

  // One small shadowless light, with smooth overlapping waves and a weak
  // timer binding. The sheets animate entirely on the GPU.
  auto* Light = NewObject<UPointLightComponent>(Owner);
  Owner->AddInstanceComponent(Light);
  Light->SetupAttachment(Root);
  Light->SetMobility(EComponentMobility::Movable);
  Light->SetRelativeLocation(Pub+FVector(0,1065,108));
  Light->SetLightColor(FLinearColor(1.f,.31f,.067f));
  Light->SetIntensity(3200.f);
  Light->SetAttenuationRadius(300.f);
  Light->SetCastShadows(false);
  Light->RegisterComponent();
  FTimerHandle Pulse;
  Owner->GetWorld()->GetTimerManager().SetTimer(Pulse,
   FTimerDelegate::CreateWeakLambda(Light,[Light]()
   {
    const float T = Light->GetWorld()->GetTimeSeconds();
    Light->SetIntensity(3200.f + 175.f*FMath::Sin(5.1f*T) +
     106.f*FMath::Sin(9.83f*T+1.f) + 58.f*FMath::Sin(16.4f*T));
   }), .0667f, true);
 }
}
