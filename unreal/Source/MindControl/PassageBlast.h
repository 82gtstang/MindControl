#pragma once
#include "CoreMinimal.h"

class AActor;
class ACharacter;
class AStaticMeshActor;
class UWorld;

namespace PassageBlast
{
 // Fissures belong to the seal actor, so hiding it removes every loose chip.
 void Mark(AStaticMeshActor* Panel,bool bFloor);
 void Play(UWorld* World,const FVector& Center,bool bFloor,bool bAtFeet=false);
 // Returns null without calling OnBlast if no supported placement is available.
 AActor* Plant(ACharacter* User,bool bStairs,TFunction<void(FVector)> OnBlast,bool bThrown=false);
}
