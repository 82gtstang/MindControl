#pragma once
#include "CoreMinimal.h"

class AStaticMeshActor;
class UWorld;

namespace PassageBlast
{
 // Fissures belong to the seal actor, so hiding it removes every loose chip.
 void Mark(AStaticMeshActor* Panel,bool bFloor);
 void Play(UWorld* World,const FVector& Center,bool bFloor);
}
