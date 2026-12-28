#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"

// Stag Inn model coordinates in centimetres. Front points out of the door
// and Across points from the dining tables to the stairs (Blender +X).
namespace StagInn
{
 inline TWeakObjectPtr<UWorld> ActiveWorld;
 inline FVector Origin=FVector::ZeroVector;
 inline FVector Front(0.,-1.,0.);
 inline FVector Across(1.,0.,0.);

 inline bool Ready(const UWorld* World)
 {
  return World && ActiveWorld.Get()==World;
 }

 inline FVector At(double X,double Y,double Z)
 {
  return Origin+Across*X-Front*Y+FVector(0.,0.,Z);
 }

 inline FVector Local(const FVector& In)
 {
  const FVector Relative=In-Origin;
  return FVector(FVector::DotProduct(Relative,Across),-FVector::DotProduct(Relative,Front),Relative.Z);
 }
}
