#pragma once

#include "CoreMinimal.h"
#include "GatheringSites.h"

class UWorld;
class UInstancedStaticMeshComponent;

namespace GatheringWorld
{
 struct Node {int32 Id=INDEX_NONE, Kind=INDEX_NONE; FVector Position=FVector::ZeroVector;};

 // Build once, before the hero replays saved cooldowns. Each instance remains
 // in its original batch throughout harvest, regrowth and save restoration.
 void Begin(UWorld* World,UInstancedStaticMeshComponent* Cuts,UInstancedStaticMeshComponent* Motes);
 void Tree(UWorld* World,const FVector& Foot,double Diameter);
 bool Plant(UWorld* World,int32 Id,int32 Kind,RavenPlan::Point Point,UInstancedStaticMeshComponent* Mesh);
 bool Clear(UWorld* World,RavenPlan::Point Point,double Radius);
 bool Ground(UWorld* World,RavenPlan::Point Point,FVector& Out);

 Node Find(UWorld* World,const FVector& ActorLocation);
 Node Nearest(UWorld* World,const FVector& ActorLocation,int32 Kind);
 bool Valid(UWorld* World,int32 Id);
 bool Harvest(UWorld* World,int32 Id);
 void Restore(UWorld* World,int32 Id);
 void Reset(UWorld* World);
 void SetMidnight(UWorld* World,bool bMidnight);
}
