#pragma once
#include "CoreMinimal.h"

class UWorld;
class UStaticMeshComponent;

namespace TownRepairs
{
 // Returns null for a normal batched lot or if the individual copy cannot
 // be created. The caller then keeps its original instancing path.
 UStaticMeshComponent* Place(UWorld* World,const TCHAR* AssetName,UStaticMeshComponent* Prototype,
                             const FTransform& WorldPose,FVector DoorFacing,float CullDistance=0.f);
 void SetDoorFacing(UStaticMeshComponent* Building,FVector DoorFacing);
 void Blast(UWorld* World,const FVector& Center);
}
